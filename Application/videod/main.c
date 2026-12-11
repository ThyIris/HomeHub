#include "hub.h"
#include "hub_log.h"
#include "jsonrpc.h"
#include "asoundlib.h"
#define _POSIX_C_SOURCE 200809L
#include "miniaudio.h"
#include "libavcodec/avcodec.h"
#include "libavutil/imgutils.h"
#include "libavutil/opt.h"
#include "libswscale/swscale.h"
#include "libavformat/avformat.h"
#include "libswresample/swresample.h"

static volatile sig_atomic_t g_quit;
static volatile sig_atomic_t g_audio_thread_quit, g_camera_thread_quit, g_video_thread_quit, g_videorec_thread_quit;
static sqlite3 *db = NULL;
static int video_socket_fd = -1;

/* 播放器运行时上下文：在主线程与音频回调线程之间共享 */
static _Atomic int g_Audio_Status, g_Audio_Mode;
static _Atomic int g_Camera_Status, g_Camera_Mode;
static _Atomic int g_Video_Status;
static _Atomic int g_VideoRec_Status;

static _Atomic bool g_Seek_Pending;
static _Atomic ma_uint64 g_Seek_Target_Frame;
static _Atomic int g_AudioPlay_SecondsChanged = -1;

static _Atomic bool g_Video_Seek_Pending = false;
static _Atomic int64_t g_Video_Seek_Target_Us = 0; /* 目标时间（微秒，即 AV_TIME_BASE 单位） */
static _Atomic int g_VideoPlay_SecondsChanged = -1;

/*
 * 判断 miniaudio 的采样格式是否超过 24 位（包含 24 位以上，如 32-bit int / 32-bit float）。
 * 返回 true 表示超限（不允许播放），false 表示 <= 24 位（允许）。
 */
static bool is_sample_over_24bit(ma_format fmt) {
    /* 32 位浮点按超 24 位拦截 */
    if (fmt == ma_format_f32) {
        return true;
    }
    /* ma_get_bytes_per_sample 返回单声道单个采样点的字节数：
     * 8-bit  -> 1 字节
     * 16-bit -> 2 字节
     * 24-bit -> 3 字节
     * 32-bit -> 4 字节（> 3 字节，视为超过 24 位）
     */
    ma_uint32 bytes_per_sample = ma_get_bytes_per_sample(fmt);
    return (bytes_per_sample > 3);
}

/*
 * 配置 ALSA 混音器指定控件的音量（百分比 0~100）。
 * card_name : 声卡名，例如 "hw:0"
 * selem_name: 简单混音器控件名，例如 "Master"、"PCM"、"DAC"、"Lineout"（可用 amixer -c X controls 查看）
 * percent   : 0 ~ 100
 */
static int set_mixer_volume_percent(const char *card_name, const char *selem_name, int percent) {
    if (percent < 0)   percent = 0;
    if (percent > 100) percent = 100;

    snd_mixer_t *mixer = NULL;
    snd_mixer_selem_id_t *sid = NULL;
    long min_vol = 0, max_vol = 0, target_vol = 0;
    int ret = 0;

    /* 1. 打开并初始化混音器句柄 */
    ret = snd_mixer_open(&mixer, 0);
    if (ret < 0) {
        printf("[Mixer] snd_mixer_open failed: %s\r\n", snd_strerror(ret));
        return ret;
    }

    ret = snd_mixer_attach(mixer, card_name);
    if (ret < 0) {
        printf("[Mixer] snd_mixer_attach %s failed: %s\r\n", card_name, snd_strerror(ret));
        goto out_close;
    }

    ret = snd_mixer_selem_register(mixer, NULL, NULL);
    if (ret < 0) {
        printf("[Mixer] snd_mixer_selem_register failed: %s\r\n", snd_strerror(ret));
        goto out_close;
    }

    ret = snd_mixer_load(mixer);
    if (ret < 0) {
        printf("[Mixer] snd_mixer_load failed: %s\r\n", snd_strerror(ret));
        goto out_close;
    }

    /* 2. 查找目标控件 */
    ret = snd_mixer_selem_id_malloc(&sid);
    if (!sid || ret < 0) {
        printf("[Mixer] snd_mixer_selem_id_malloc failed\r\n");
        goto out_close;
    }
    snd_mixer_selem_id_set_index(sid, 0);
    snd_mixer_selem_id_set_name(sid, selem_name);

    snd_mixer_elem_t *elem = snd_mixer_find_selem(mixer, sid);
    if (!elem) {
        printf("[Mixer] snd_mixer_find_selem failed: %s\n", selem_name);
        ret = -ENODEV;
        goto out_sid;
    }

    /* 3. 获取音量范围并按百分比映射写入（所有声道同步设置） */
    if (snd_mixer_selem_has_playback_volume(elem)) {
        snd_mixer_selem_get_playback_volume_range(elem, &min_vol, &max_vol);
        if (max_vol > min_vol) {
            target_vol = min_vol + ((max_vol - min_vol) * percent) / 100;
        } else {
            target_vol = min_vol;
        }
        ret = snd_mixer_selem_set_playback_volume_all(elem, target_vol);
        if (ret < 0) {
            printf("[Mixer] %s set_playback_volume failed: %s\n", selem_name, snd_strerror(ret));
            goto out_sid;
        }
    }

    ret = 0;
out_sid:
    snd_mixer_selem_id_free(sid);
out_close:
    snd_mixer_close(mixer);
    return ret;
}

/* 外部线程调用：传入目标时间（秒），转换为帧号并置位跳转请求 */
int AudioPlay_SeekSec(ma_decoder *decoder, int target_sec) {
    if (!decoder || target_sec < 0) {
        return -1;
    }

    ma_uint32 sample_rate = decoder->outputSampleRate;
    if (sample_rate == 0) {
        return -1;
    }

    ma_uint64 total_frames = 0;
    ma_uint64 target_frame = ((ma_uint64)target_sec * sample_rate);

    /* 若能获取总帧数，做上限钳位，防止越界 */
    if (ma_decoder_get_length_in_pcm_frames(decoder, &total_frames) == MA_SUCCESS && total_frames > 0) {
        if (target_frame >= total_frames) {
            target_frame = total_frames > 0 ? total_frames - 1 : 0;
        }
    }

    atomic_store(&g_Seek_Target_Frame, target_frame);
    atomic_store(&g_Seek_Pending, true);
    return 0;
}

/*
 * miniaudio 音频输出回调函数：
 * 当 ALSA 需要下一批 PCM 数据时，由 miniaudio 内部音频线程调用。
 * 注意：回调函数内尽量保持轻量，不要做耗时 I/O 或加粗锁。
 */
static void On_AudioPlay(ma_device *pDevice, void *pOutput, const void *pInput, ma_uint32 frameCount) {
    (void)pInput; /* 纯播放模式不使用输入缓冲 */
    ma_decoder *decoder = (ma_decoder *)pDevice->pUserData;
    if (!decoder || !pOutput) {
        return;
    }

    /* 1 帧 = 所有声道各 1 个采样点的总字节数（miniaudio 默认交错排列：L, R, L, R...） */
    ma_uint32 bytes_per_frame = ma_get_bytes_per_frame(pDevice->playback.format, pDevice->playback.channels);

    if (atomic_exchange(&g_Seek_Pending, false)) {
        ma_uint64 seek_frame = atomic_load(&g_Seek_Target_Frame);
        ma_result seek_res = ma_decoder_seek_to_pcm_frame(decoder, seek_frame);
        if (seek_res != MA_SUCCESS) {
            /* 跳转失败时输出静音，避免把无效缓冲送入 ALSA */
            memset(pOutput, 0, (size_t)frameCount * bytes_per_frame);
            return;
        }
    }

    /* 若处于暂停、已播完或请求退出，输出静音帧，且不推进解码器读取位置 */
    if (atomic_load(&g_Audio_Status) == VIDEOD_PARAM_PAUSE || atomic_load(&g_Audio_Status) == VIDEOD_PARAM_STOP) {
        ma_uint32 total_bytes = frameCount * bytes_per_frame;
        memset(pOutput, 0, total_bytes);
        return;
    }

    /* 从 WAV 解码器读取 frameCount 帧 PCM 数据 */
    ma_uint64 frames_read = 0;
    ma_result res = ma_decoder_read_pcm_frames(decoder, pOutput, frameCount, &frames_read);

    /* 若读到的帧数少于请求帧数（通常在文件末尾），剩余部分填 0 避免杂音 */
    if (frames_read < frameCount) {
        ma_uint8 *dst = (ma_uint8 *)pOutput + (frames_read * bytes_per_frame);
        ma_uint32 remain_bytes = (frameCount - (ma_uint32)frames_read) * bytes_per_frame;
        memset(dst, 0, remain_bytes);
    }

    if (res != MA_SUCCESS || frames_read == 0) {
        atomic_store(&g_Audio_Status, VIDEOD_PARAM_STOP);
    }
}

int AudioPlay_Start(char *path_name, ma_decoder_config *dec_cfg, ma_decoder *decoder, ma_context *context, ma_device_id *dev_id, ma_device_config *dev_cfg, ma_device *device){
    int ret = 0;
    ma_result res;
 
    memset(dev_id, 0, sizeof(ma_device_id));
    // 打开并解析 WAV 文件，跟随其参数并检查采样位数 <= 24 位
    *dec_cfg = ma_decoder_config_init_default();
    /* 不强制指定 outputFormat / channels / sampleRate，让解码器按 WAV 文件自身参数输出 */
    res = ma_decoder_init_file(path_name, dec_cfg, decoder);
    if (res != MA_SUCCESS) {
        ret = res;
        HubLog(HUB_LOG_ERROR, "ma_decoder_init_file failed", true, db);
        HubLog(HUB_LOG_ERROR, "ma_decoder_init_file failed", false, NULL);
        goto deinit1;
    }

    ma_format fmt        = decoder->outputFormat;
    ma_uint32 channels   = decoder->outputChannels;
    ma_uint32 sample_rate = decoder->outputSampleRate;
    ma_uint32 bits_per_sample = ma_get_bytes_per_sample(fmt) * 8;

    printf("[INFO] audio: %s (%u-bit), channels: %u, sample_rate: %u Hz\r\n", ma_get_format_name(fmt), bits_per_sample, channels, sample_rate);

    /* 限制采样位数不能超过 24 位 */
    if (is_sample_over_24bit(fmt)) {
        HubLog(HUB_LOG_ERROR, "no support for more than 24bits", true, db);
        HubLog(HUB_LOG_ERROR, "no support for more than 24bits", false, NULL);
        goto deinit2;
    }


    // 初始化 ALSA 上下文与指定 hw:x,y 的播放设备
    res = ma_context_init(NULL, 0, NULL, context);
    if (res != MA_SUCCESS) {
        HubLog(HUB_LOG_ERROR, "ma_context_init failed", true, db);
        HubLog(HUB_LOG_ERROR, "ma_context_init failed", false, NULL);
        goto deinit2;
    }
    
    snprintf(dev_id->alsa, sizeof(dev_id->alsa), "%s", ALSA_CARD_DEVICE);
    
    *dev_cfg = ma_device_config_init(ma_device_type_playback);
    dev_cfg->playback.pDeviceID = dev_id;       /* 指定声卡号与链路号，如 "hw:0,0" */
    dev_cfg->playback.format    = fmt;        /* 跟随 WAV 采样格式 */
    dev_cfg->playback.channels  = channels;   /* 跟随 WAV 声道数 */
    dev_cfg->sampleRate         = sample_rate;/* 跟随 WAV 采样率 */
    /* miniaudio 默认按交错模式（interleaved）提供缓冲，且要求 dataCallback 回调 */
    dev_cfg->dataCallback       = On_AudioPlay;
    dev_cfg->pUserData          = decoder;

    ma_uint64 total_frames = 0;
    double duration_sec = 0.0;

    res = ma_device_init(context, dev_cfg, device);
    if (res != MA_SUCCESS) {
        HubLog(HUB_LOG_ERROR, "ma_device_init failed", true, db);
        HubLog(HUB_LOG_ERROR, "ma_device_init failed", false, NULL);
        goto deinit3;
    }

    // 告诉 guid 音频时长
    res = ma_decoder_get_length_in_pcm_frames(decoder, &total_frames);
    if (res == MA_SUCCESS && sample_rate > 0) {
        duration_sec = (double)total_frames / (double)sample_rate;
        ret = CJson_SocketSend(VIDEOD_AUDIO_OBJECT_NAME, VIDEOD_AUDIO_ACTION_GET_TIME, duration_sec+1, false, video_socket_fd, GUID_SOCKET_PATHNAME);
        if(ret < 0){
            HubLog(HUB_LOG_ERROR, "Failed to send to guid", true, db);
            HubLog(HUB_LOG_ERROR, "Failed to send to guid", false, db);
        }
    } else {
        goto deinit;
    }

    res = ma_device_start(device);
    if (res != MA_SUCCESS) {
        HubLog(HUB_LOG_ERROR, "ma_device_start failed", true, db);
        HubLog(HUB_LOG_ERROR, "ma_device_start failed", false, NULL);
        goto deinit;
    }

    return 0;

deinit:
    ma_device_uninit(device);
deinit3:
    ma_context_uninit(context);
deinit2:
    ma_decoder_uninit(decoder);
deinit1:
    ret = CJson_SocketSend(VIDEOD_AUDIO_OBJECT_NAME, VIDEOD_AUDIO_ACTION_GET_TIME, -1, false, video_socket_fd, GUID_SOCKET_PATHNAME);
    if(ret < 0){
        HubLog(HUB_LOG_ERROR, "Failed to send to guid", true, db);
        HubLog(HUB_LOG_ERROR, "Failed to send to guid", false, db);
    }
    return ret;
}

void AudioPlay_Stop(ma_decoder *decoder, ma_context *context, ma_device *device){
    ma_device_uninit(device);
    ma_context_uninit(context);
    ma_decoder_uninit(decoder);
}

static void On_AudioRecord(ma_device *pDevice, void *pOutput, const void *pInput, ma_uint32 frameCount) {
    ma_uint64 frames_written;
    ma_encoder *encoder = (ma_encoder *)pDevice->pUserData;
    if (!encoder || !pInput || !frameCount) {
        return;
    }

    if (atomic_load(&g_Audio_Status) == VIDEOD_PARAM_PAUSE || atomic_load(&g_Audio_Status) == VIDEOD_PARAM_STOP) {
        return;
    }
    
    ma_result res = ma_encoder_write_pcm_frames(encoder, pInput, frameCount, &frames_written);
    if (res != MA_SUCCESS || frames_written == 0) {
        atomic_store(&g_Audio_Status, VIDEOD_PARAM_STOP);
    }
}

int AudioRecord_Start(char *path_name, ma_encoder_config *enc_cfg, ma_encoder *encoder, ma_context *context, ma_device_id *dev_id, ma_device_config *dev_cfg, ma_device *device){
    int ret = 0;
    ma_result res;
 
    memset(dev_id, 0, sizeof(ma_device_id));
    *enc_cfg = ma_encoder_config_init(ma_encoding_format_wav, ma_format_s16, AUDIO_RECORD_CHANNELS, AUDIO_RECORD_SAMPLE_RATE);
    res = ma_encoder_init_file(path_name, enc_cfg, encoder);
    if (res != MA_SUCCESS) {
        ret = res;
        HubLog(HUB_LOG_ERROR, "ma_encoder_init_file failed", true, db);
        HubLog(HUB_LOG_ERROR, "ma_encoder_init_file failed", false, NULL);
        goto deinit1;
    }

    // 初始化 ALSA 上下文与指定 hw:x,y 的播放设备
    res = ma_context_init(NULL, 0, NULL, context);
    if (res != MA_SUCCESS) {
        HubLog(HUB_LOG_ERROR, "ma_context_init failed", true, db);
        HubLog(HUB_LOG_ERROR, "ma_context_init failed", false, NULL);
        goto deinit2;
    }
    
    snprintf(dev_id->alsa, sizeof(dev_id->alsa), "%s", ALSA_CARD_DEVICE);
    
    *dev_cfg = ma_device_config_init(ma_device_type_capture);
    dev_cfg->capture.pDeviceID = dev_id;       /* 指定声卡号与链路号，如 "hw:0,0" */
    dev_cfg->capture.format    = ma_format_s16;
    dev_cfg->capture.channels  = AUDIO_RECORD_CHANNELS;
    dev_cfg->sampleRate         = AUDIO_RECORD_SAMPLE_RATE;
    /* miniaudio 默认按交错模式（interleaved）提供缓冲，且要求 dataCallback 回调 */
    dev_cfg->dataCallback       = On_AudioRecord;
    dev_cfg->pUserData          = encoder;

    res = ma_device_init(context, dev_cfg, device);
    if (res != MA_SUCCESS) {
        HubLog(HUB_LOG_ERROR, "ma_device_init failed", true, db);
        HubLog(HUB_LOG_ERROR, "ma_device_init failed", false, NULL);
        goto deinit3;
    }

    res = ma_device_start(device);
    if (res != MA_SUCCESS) {
        HubLog(HUB_LOG_ERROR, "ma_device_start failed", true, db);
        HubLog(HUB_LOG_ERROR, "ma_device_start failed", false, NULL);
        goto deinit;
    }

    return 0;

deinit:
    ma_device_uninit(device);
deinit3:
    ma_context_uninit(context);
deinit2:
    ma_encoder_uninit(encoder);
deinit1:
    return ret;
}

void AudioRecord_Stop(ma_encoder *encoder, ma_context *context, ma_device *device){
    ma_device_uninit(device);
    ma_context_uninit(context);
    ma_encoder_uninit(encoder);
}

static int rb_init(RingBuffer_t *rb, size_t capacity_bytes) {
    memset(rb, 0, sizeof(*rb));
    rb->buf = (uint8_t *)calloc(capacity_bytes, sizeof(uint8_t));
    if (!rb->buf) {
        return -1;
    }
    rb->cap = capacity_bytes;
    return 0;
}

/* 清空环形缓冲区（调用方需持有 rb->mtx，或在无并发访问时调用） */
static void rb_clear(RingBuffer_t *rb) {
    if (!rb) {
        return;
    }
    rb->read_pos  = 0;
    rb->write_pos = 0;
    rb->used      = 0;
}

static void rb_deinit(RingBuffer_t *rb) {
    free(rb->buf);
    memset(rb, 0, sizeof(*rb));
}

/* 写入数据：若缓冲区快满，丢弃最旧数据以保证低延迟、不阻塞音频回调 */
static void rb_write(RingBuffer_t *rb, const uint8_t *data, size_t bytes) {
    if (!rb || !rb->buf || !data || !bytes || bytes > rb->cap) {
        return;
    }

    size_t free_bytes = rb->cap - rb->used;
    if (bytes > free_bytes) {
        size_t drop = bytes - free_bytes;
        rb->read_pos = (rb->read_pos + drop) % rb->cap;
        rb->used -= drop;
    }

    size_t rest = rb->cap - rb->write_pos;
    if (rest > bytes) {
        rest = bytes;
    }
    memcpy(rb->buf + rb->write_pos, data, rest);
    if (bytes > rest) {
        memcpy(rb->buf, data + rest, bytes - rest);
    }

    rb->write_pos = (rb->write_pos + bytes) % rb->cap;
    rb->used += bytes;
}

/* 读取数据：返回实际读到的字节数 */
static size_t rb_read(RingBuffer_t *rb, uint8_t *out, size_t bytes) {
    if (!rb || !rb->buf || !out || !bytes) {
        return 0;
    }

    size_t to_read = (bytes < rb->used) ? bytes : rb->used;

    size_t rest = rb->cap - rb->read_pos;
    if (rest > to_read) {
        rest = to_read;
    }
    memcpy(out, rb->buf + rb->read_pos, rest);
    if (to_read > rest) {
        memcpy(out + rest, rb->buf, to_read - rest);
    }

    rb->read_pos = (rb->read_pos + to_read) % rb->cap;
    rb->used -= to_read;

    return to_read;
}

static void On_AudioRecordToPlay(ma_device *pDevice, void *pOutput, const void *pInput, ma_uint32 frameCount) {
    size_t total_bytes = (size_t)frameCount * ma_get_bytes_per_frame(ma_format_s16, AUDIO_RECORD_CHANNELS);

    RingBuffer_t *rb = (RingBuffer_t *)pDevice->pUserData;
    if (!rb || !frameCount) {
        return;
    }

    if (atomic_load(&g_Audio_Status) == VIDEOD_PARAM_PAUSE || atomic_load(&g_Audio_Status) == VIDEOD_PARAM_STOP) {
        return;
    }

    /* 1. 采集侧：始终把刚录到的 PCM 写入环形缓冲区（也可按需在暂停时清空/停写） */
    if (pInput != NULL) {
        rb_write(rb, (const uint8_t *)pInput, total_bytes);
    }

    /* 2. 播放侧：未处于播放状态时输出静音 */
    if (pOutput != NULL) {
        size_t got = rb_read(rb, (uint8_t *)pOutput, total_bytes);
        /* 缓冲暂时不足时，剩余部分补零，避免残留旧数据导致杂音 */
        if (got < total_bytes) {
            memset((uint8_t *)pOutput + got, 0, total_bytes - got);
        }
    }
}

int AudioRecordToPlay_Start(RingBuffer_t *rb, ma_context *context, ma_device_id *play_dev_id, ma_device_id *capture_dev_id, ma_device_config *dev_cfg, ma_device *device){
    int ret = 0;
    ma_result res;
    ma_uint32 bytes_per_frame = ma_get_bytes_per_frame(ma_format_s16, AUDIO_RECORD_CHANNELS);
 
    memset(play_dev_id, 0, sizeof(ma_device_id));
    memset(capture_dev_id, 0, sizeof(ma_device_id));

    size_t rb_bytes = (size_t)AUDIO_RECORD_SAMPLE_RATE * bytes_per_frame / 4;  // can save 250ms data
    if (rb_init(rb, rb_bytes) < 0) {
        HubLog(HUB_LOG_ERROR, "calloc ring buffer failed", true, db);
        HubLog(HUB_LOG_ERROR, "calloc ring buffer failed", false, NULL);
        goto deinit1;
    }

    // 初始化 ALSA 上下文与指定 hw:x,y 的播放设备
    res = ma_context_init(NULL, 0, NULL, context);
    if (res != MA_SUCCESS) {
        HubLog(HUB_LOG_ERROR, "ma_context_init failed", true, db);
        HubLog(HUB_LOG_ERROR, "ma_context_init failed", false, NULL);
        goto deinit2;
    }
    
    snprintf(play_dev_id->alsa, sizeof(play_dev_id->alsa), "%s", ALSA_CARD_DEVICE);
    snprintf(capture_dev_id->alsa, sizeof(capture_dev_id->alsa), "%s", ALSA_CARD_DEVICE);
    
    *dev_cfg = ma_device_config_init(ma_device_type_duplex);
    dev_cfg->playback.pDeviceID = play_dev_id;
    dev_cfg->playback.format    = ma_format_s16;
    dev_cfg->playback.channels  = AUDIO_RECORD_CHANNELS;
    dev_cfg->capture.pDeviceID = capture_dev_id;       /* 指定声卡号与链路号，如 "hw:0,0" */
    dev_cfg->capture.format    = ma_format_s16;        /* 跟随 WAV 采样格式 */
    dev_cfg->capture.channels  = AUDIO_RECORD_CHANNELS;   /* 跟随 WAV 声道数 */
    dev_cfg->sampleRate         = AUDIO_RECORD_SAMPLE_RATE;/* 跟随 WAV 采样率 */
    /* miniaudio 默认按交错模式（interleaved）提供缓冲，且要求 dataCallback 回调 */
    dev_cfg->periodSizeInFrames = 256;          /* 偏小利于降低边录边播延迟 */
    dev_cfg->periods            = 3;
    dev_cfg->dataCallback       = On_AudioRecordToPlay;
    dev_cfg->pUserData          = rb;

    res = ma_device_init(context, dev_cfg, device);
    if (res != MA_SUCCESS) {
        HubLog(HUB_LOG_ERROR, "ma_device_init failed", true, db);
        HubLog(HUB_LOG_ERROR, "ma_device_init failed", false, NULL);
        goto deinit3;
    }

    res = ma_device_start(device);
    if (res != MA_SUCCESS) {
        HubLog(HUB_LOG_ERROR, "ma_device_start failed", true, db);
        HubLog(HUB_LOG_ERROR, "ma_device_start failed", false, NULL);
        goto deinit;
    }

    return 0;

deinit:
    ma_device_uninit(device);
deinit3:
    ma_context_uninit(context);
deinit2:
    rb_deinit(rb);
deinit1:
    return ret;
}

void AudioRecordToPlay_Stop(RingBuffer_t *rb, ma_context *context, ma_device *device){
    ma_device_uninit(device);
    ma_context_uninit(context);
    rb_deinit(rb);
}

void *Audio_Thread(void *arg){
    char *path_name = (char *)arg;
    int ret = 0;
    ma_decoder_config dec_cfg;
    ma_decoder decoder;
    ma_encoder_config enc_cfg;
    ma_encoder encoder;
    ma_context context;
    ma_device_id play_dev_id = {0}, record_dev_id = {0};
    ma_device_config dev_cfg;
    ma_device device;
    RingBuffer_t rb;
    int mode = atomic_load(&g_Audio_Mode);
    
    switch(mode){
        case VIDEOD_PARAM_PLAY_MODE:{
            ret = AudioPlay_Start(path_name, &dec_cfg, &decoder, &context, &play_dev_id, &dev_cfg, &device);
            if(ret < 0){
                HubLog(HUB_LOG_ERROR, "AudioPlay_Start failed", true, db);
                HubLog(HUB_LOG_ERROR, "AudioPlay_Start failed", false, NULL);
                goto deinit;
            }
            
            break;
        }
        case VIDEOD_PARAM_RECORD_MODE:{
            ret = AudioRecord_Start(path_name, &enc_cfg, &encoder, &context, &record_dev_id, &dev_cfg, &device);
            if(ret < 0){
                HubLog(HUB_LOG_ERROR, "AudioPlay_Start failed", true, db);
                HubLog(HUB_LOG_ERROR, "AudioPlay_Start failed", false, NULL);
                goto deinit;
            }
            
            break;
        }
        case VIDEOD_PARAM_RECORD_TO_PLAY_MODE:{
            ret = AudioRecordToPlay_Start(&rb, &context, &play_dev_id, &record_dev_id, &dev_cfg, &device);
            if(ret < 0){
                HubLog(HUB_LOG_ERROR, "AudioRecordToPlay_Start failed", true, db);
                HubLog(HUB_LOG_ERROR, "AudioRecordToPlay_Start failed", false, NULL);
                goto deinit;
            }
            
            break;
        }
        default:{
            goto deinit;
        }
    }

    int seconds;
    while(!g_audio_thread_quit){
        seconds = atomic_load(&g_AudioPlay_SecondsChanged);
        if(mode == VIDEOD_PARAM_PLAY_MODE && seconds >= 0){
            atomic_store(&g_AudioPlay_SecondsChanged, -1);
            AudioPlay_SeekSec(&decoder, seconds);
        }
        if((atomic_load(&g_Audio_Status) == VIDEOD_PARAM_STOP) || (atomic_load(&g_Audio_Status) == VIDEOD_PARAM_PAUSE && mode == VIDEOD_PARAM_RECORD_TO_PLAY_MODE))
            g_audio_thread_quit = 1;
        else
            usleep(10000);
    }

    switch(mode){
        case VIDEOD_PARAM_PLAY_MODE:{
            AudioPlay_Stop(&decoder, &context, &device);
            break;
        }
        case VIDEOD_PARAM_RECORD_MODE:{
            AudioRecord_Stop(&encoder, &context, &device);
            break;
        }
        case VIDEOD_PARAM_RECORD_TO_PLAY_MODE:{
            AudioRecordToPlay_Stop(&rb, &context, &device);
            break;
        }
        default:{
            goto deinit;
        }
    }
    
deinit:
    atomic_store(&g_Audio_Status, VIDEOD_PARAM_STOP);
    g_audio_thread_quit = 1;

    HubLog(HUB_LOG_WARN, "videod audio thread exit", false, NULL);
    HubLog(HUB_LOG_WARN, "videod audio thread exit", true, db);

    return((void *)ret);
}

static int CameraInit(int *camera_fd, struct v4l2_requestbuffers *rb, void **bufs, unsigned int *bufs_length, unsigned int width, unsigned int height, unsigned int capture_fmt){
    int ret = 0;
    struct v4l2_capability cap = {0};
    struct v4l2_format fmt = {0};
    struct v4l2_buffer buf = {0};

    *camera_fd = open(CAMERA_DEVICE, O_RDWR);
    if (*camera_fd < 0) {
        HubLog(HUB_LOG_ERROR, "open camera device failed", true, db);
        ret = *camera_fd;
        goto deinit1;
    }
    ret = ioctl(*camera_fd, VIDIOC_QUERYCAP, &cap);
    if (ret < 0){
        HubLog(HUB_LOG_ERROR, "can not get camera capability", true, db);
        HubLog(HUB_LOG_ERROR, "can not get camera capability", false, NULL);
        goto deinit1;
    }

    if(!(cap.capabilities & V4L2_CAP_VIDEO_CAPTURE)) {
        HubLog(HUB_LOG_ERROR, "can not get camera capability", true, db);
        HubLog(HUB_LOG_ERROR, "can not get camera capability", false, NULL);
        goto deinit1;
    }
    
    if(!(cap.capabilities & V4L2_CAP_STREAMING)) {
        HubLog(HUB_LOG_ERROR, "does not support streaming", true, db);
        HubLog(HUB_LOG_ERROR, "does not support streaming", false, NULL);
        goto deinit1;
    }

    // fmtdesc.index = 0;
    // fmtdesc.type  = V4L2_BUF_TYPE_VIDEO_CAPTURE;  // 指定type为"捕获"
    // while (1) {
    //     /* 枚举格式 */
    //     if (ioctl(fd, VIDIOC_ENUM_FMT, &fmtdesc) < 0)
    //         break;

    //     fsenum.index = 0;
    //     while (1) {
    //         /* 枚举这种格式所支持的帧大小 */
    //         fsenum.pixel_format = fmtdesc.pixelformat;
    //         if (ioctl(fd, VIDIOC_ENUM_FRAMESIZES, &fsenum) == 0) 
    //             printf("format %s,%d, framesize %d: %d x %d\r\n", fmtdesc.description, fmtdesc.pixelformat, fsenum.index, fsenum.discrete.width, fsenum.discrete.height);
    //         else
    //             break;

    //         fsenum.index++;
    //     }

    //     fmtdesc.index++;
    // }

    /* 设置格式 */
    fmt.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    fmt.fmt.pix.width = width;
    fmt.fmt.pix.height = height;
    fmt.fmt.pix.pixelformat = capture_fmt;
    fmt.fmt.pix.field = V4L2_FIELD_ANY;
    ret = ioctl(*camera_fd, VIDIOC_S_FMT, &fmt);
    if(ret < 0){
        HubLog(HUB_LOG_ERROR, "camera set format failed", true, db);
        HubLog(HUB_LOG_ERROR, "camera set format failed", false, NULL);
        goto deinit1;
    }

    rb->count = CAMERA_BUFFER_NUM;
    rb->type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    rb->memory = V4L2_MEMORY_MMAP;
    ret = ioctl(*camera_fd, VIDIOC_REQBUFS, rb);
    if(ret < 0){
        HubLog(HUB_LOG_ERROR, "camera request buffers failed", true, db);
        HubLog(HUB_LOG_ERROR, "camera request buffers failed", false, NULL);
        goto deinit1;
    }

    // printf("rb.count = %d\r\n", rb.count);
    /* 申请成功后, mmap buffer */
    buf.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    buf.memory = V4L2_MEMORY_MMAP;
    for(unsigned int i = 0; i < rb->count; i++) {
        buf.index = i;
        ret = ioctl(*camera_fd, VIDIOC_QUERYBUF, &buf);
        if (ret < 0){
            HubLog(HUB_LOG_ERROR, "camera query buffer failed", true, db);
            HubLog(HUB_LOG_ERROR, "camera query buffer failed", false, NULL);
            goto deinit;
        }
        bufs_length[i] = buf.length;
        /* mmap */
        bufs[i] = mmap(NULL, bufs_length[i], PROT_READ | PROT_WRITE, MAP_SHARED, *camera_fd, buf.m.offset);
        if(bufs[i] == MAP_FAILED) {
            perror("Unable to map buffer");
            HubLog(HUB_LOG_ERROR, "camera mmap buffer failed", true, db);
            goto deinit;
        }
    }

    // 入队
    buf.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    buf.memory = V4L2_MEMORY_MMAP;
    for(unsigned int i = 0; i < rb->count; i++) {
        buf.index = i;
        ret = ioctl(*camera_fd, VIDIOC_QBUF, &buf);
        if(ret < 0)
        {
            perror("Unable to queue buffer");
            HubLog(HUB_LOG_ERROR, "camera queue buffer failed", true, db);
            goto deinit;
        }
    }

    return 0;

deinit:
    for(unsigned int i = 0; i < rb->count; i++)
        munmap(bufs[i], bufs_length[i]);
deinit1:
    close(*camera_fd);

    return ret;
}

static int LCDRGB565_Init(int *lcd_fd, unsigned char **fb_base, struct fb_var_screeninfo *var, struct fb_fix_screeninfo *fix, unsigned int* screen_size){
    int ret;
    int nBuffers;

    *lcd_fd = open(LCD_FB_DEVICE, O_RDWR);
    if (*lcd_fd < 0) {
        HubLog(HUB_LOG_ERROR, "open lcd fb device failed", true, db);
        ret = *lcd_fd;
        return ret;
    }
    
    ret = ioctl(*lcd_fd, FBIOGET_VSCREENINFO, var);
    if (ret < 0) {
        HubLog(HUB_LOG_ERROR, "can not get lcd fb var", true, db);
        HubLog(HUB_LOG_ERROR, "can not get lcd fb var", false, NULL);
        goto deinit;
    }

    var->bits_per_pixel = 16;
    var->red.offset     = 11;
    var->red.length     = 5;
    var->red.msb_right  = 0;

    var->green.offset   = 5;
    var->green.length   = 6;
    var->green.msb_right= 0;

    var->blue.offset    = 0;
    var->blue.length    = 5;
    var->blue.msb_right = 0;

    var->transp.offset  = 0;
    var->transp.length  = 0;

    ret = ioctl(*lcd_fd, FBIOPUT_VSCREENINFO, var);
    if (ret < 0) {
        HubLog(HUB_LOG_ERROR, "can not set lcd fb var", true, db);
        HubLog(HUB_LOG_ERROR, "can not set lcd fb var", false, NULL);
        goto deinit;
    }

    ret = ioctl(*lcd_fd, FBIOGET_FSCREENINFO, fix);
    if (ret < 0) {
        HubLog(HUB_LOG_ERROR, "can not get lcd fb fix", true, db);
        HubLog(HUB_LOG_ERROR, "can not get lcd fb fix", false, NULL);
        goto deinit;
    }

    *screen_size = var->xres * var->yres * var->bits_per_pixel / 8;
    nBuffers = fix->smem_len / *screen_size;
    *fb_base = mmap(NULL, fix->smem_len, PROT_READ | PROT_WRITE, MAP_SHARED, *lcd_fd, 0);
    if(fb_base == MAP_FAILED){
        HubLog(HUB_LOG_ERROR, "lcd fb mmap failed", true, db);
        HubLog(HUB_LOG_ERROR, "lcd fb mmap failed", false, NULL);
        goto deinit;
    }

    var->yres_virtual = nBuffers * var->yres;
    ret = ioctl(*lcd_fd, FBIOPUT_VSCREENINFO, var);
    if(ret < 0){
        HubLog(HUB_LOG_ERROR, "can not set lcd fb var", true, db);
        HubLog(HUB_LOG_ERROR, "can not set lcd fb var", false, NULL);
        goto deinit;
    }

    return 0;

deinit:
    close(*lcd_fd);

    return ret;
}

static int PXP_Init(int *pxp_fd, PicFmt_t *src_fmt, PicFmt_t *dest_fmt, void **in_bufs, unsigned int *in_buf_len, unsigned int *in_buf_count, void **out_bufs, unsigned int *out_buf_len, unsigned int *out_buf_count){
    int ret = 0;
    struct v4l2_capability cap;
    struct v4l2_format fmt_out = {0}, fmt_cap = {0};
    struct v4l2_requestbuffers req = {0};
    struct v4l2_buffer b = {0};

    *pxp_fd = open(PXP_DEVICE, O_RDWR);
    if (*pxp_fd < 0) {
        perror("open pxp device failed");
        HubLog(HUB_LOG_ERROR, "open pxp device failed", true, db);
        HubLog(HUB_LOG_ERROR, "open pxp device failed", false, NULL);
        goto deinit;
    }

    ret = ioctl(*pxp_fd, VIDIOC_QUERYCAP, &cap);
    if (ret < 0) {
        HubLog(HUB_LOG_ERROR, "can not get camera capability", true, db);
        HubLog(HUB_LOG_ERROR, "can not get camera capability", false, NULL);
        goto deinit;
    }

    if(!(cap.capabilities & V4L2_CAP_STREAMING)){
        HubLog(HUB_LOG_ERROR, "no support for streaming", true, db);
        HubLog(HUB_LOG_ERROR, "no support for streaming", false, NULL);
        goto deinit;
    }

    // 设置 PxP 输入格式：OUTPUT 队列 = RGB565
    fmt_out.type = V4L2_BUF_TYPE_VIDEO_OUTPUT;
    fmt_out.fmt.pix.width = src_fmt->width;
    fmt_out.fmt.pix.height = src_fmt->height;
    fmt_out.fmt.pix.pixelformat = src_fmt->pixelformat;
    fmt_out.fmt.pix.field = V4L2_FIELD_NONE;
    ret = ioctl(*pxp_fd, VIDIOC_S_FMT, &fmt_out);
    if (ret < 0) {
        HubLog(HUB_LOG_ERROR, "can not set pxp fmt", true, db);
        HubLog(HUB_LOG_ERROR, "can not set pxp fmt", false, NULL);
        goto deinit;
    }

    // 设置 PxP 输出格式：CAPTURE 队列 = YUYV
    fmt_cap.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    fmt_cap.fmt.pix.width = dest_fmt->width;
    fmt_cap.fmt.pix.height = dest_fmt->height;
    fmt_cap.fmt.pix.pixelformat = dest_fmt->pixelformat;
    fmt_cap.fmt.pix.field = V4L2_FIELD_NONE;
    ret = ioctl(*pxp_fd, VIDIOC_S_FMT, &fmt_cap);
    if (ret < 0) {
        HubLog(HUB_LOG_ERROR, "can not set pxp fmt", true, db);
        HubLog(HUB_LOG_ERROR, "can not set pxp fmt", false, NULL);
        goto deinit;
    }

    // 申请并 mmap OUTPUT 缓冲区（放输入）
    req.count = *in_buf_count;
    req.type = V4L2_BUF_TYPE_VIDEO_OUTPUT;
    req.memory = V4L2_MEMORY_MMAP;
    ret = ioctl(*pxp_fd, VIDIOC_REQBUFS, &req);
    if (ret < 0) {
        perror("VIDIOC_REQBUFS OUTPUT");
        HubLog(HUB_LOG_ERROR, "pxp request bufs failed", true, db);
        HubLog(HUB_LOG_ERROR, "pxp request bufs failed", false, NULL);
        goto deinit;
    }

    *in_buf_count = req.count;
    b.type = V4L2_BUF_TYPE_VIDEO_OUTPUT;
    b.memory = V4L2_MEMORY_MMAP;
    for (int i = 0; i < req.count; i++) {
        b.index = i;
        ret = ioctl(*pxp_fd, VIDIOC_QUERYBUF, &b);
        if(ret < 0){
            HubLog(HUB_LOG_ERROR, "pxp query bufs failed", true, db);
            HubLog(HUB_LOG_ERROR, "pxp query bufs failed", false, NULL);
            goto deinit1;
        }
        in_buf_len[i] = b.length;
        in_bufs[i] = mmap(NULL, b.length, PROT_READ | PROT_WRITE, MAP_SHARED, *pxp_fd, b.m.offset);
    }

    // 申请并 mmap CAPTURE 缓冲区（取输出）
    req.count = *out_buf_count;
    req.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    req.memory = V4L2_MEMORY_MMAP;
    ret = ioctl(*pxp_fd, VIDIOC_REQBUFS, &req);
    if (ret < 0) {
        perror("VIDIOC_REQBUFS OUTPUT");
        HubLog(HUB_LOG_ERROR, "pxp request bufs failed", true, db);
        HubLog(HUB_LOG_ERROR, "pxp request bufs failed", false, NULL);
        goto deinit1;
    }

    *out_buf_count = req.count;
    b.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    b.memory = V4L2_MEMORY_MMAP;
    for (int i = 0; i < req.count; i++) {
        b.index = i;
        ret = ioctl(*pxp_fd, VIDIOC_QUERYBUF, &b);
        if(ret < 0){
            HubLog(HUB_LOG_ERROR, "pxp query bufs failed", true, db);
            HubLog(HUB_LOG_ERROR, "pxp query bufs failed", false, NULL);
            goto deinit2;
        }

        out_buf_len[i] = b.length;
        out_bufs[i] = mmap(NULL, b.length, PROT_READ | PROT_WRITE, MAP_SHARED, *pxp_fd, b.m.offset);

        // 先把 CAPTURE 缓冲入队，等硬件填数据
        ret = ioctl(*pxp_fd, VIDIOC_QBUF, &b);
        if(ret < 0){
            HubLog(HUB_LOG_ERROR, "pxp queue buf failed", true, db);
            HubLog(HUB_LOG_ERROR, "pxp queue buf failed", false, NULL);
            goto deinit2;
        }
    }

    // 启动双向流
    enum v4l2_buf_type t_out = V4L2_BUF_TYPE_VIDEO_OUTPUT;
    enum v4l2_buf_type t_cap = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    if ((ret = ioctl(*pxp_fd, VIDIOC_STREAMON, &t_out)) < 0 || (ret = ioctl(*pxp_fd, VIDIOC_STREAMON, &t_cap)) < 0) {
        perror("pxp stream on failed");
        HubLog(HUB_LOG_ERROR, "pxp stream on failed", true, db);
        goto deinit3;
    }

    return 0;

deinit3:
    ioctl(*pxp_fd, VIDIOC_STREAMOFF, &t_out);
    ioctl(*pxp_fd, VIDIOC_STREAMOFF, &t_cap);
deinit2:
    for(int i = 0; i < *out_buf_count; i++){
        munmap(out_bufs[i], out_buf_len[i]);
    }
deinit1:
    for(int i = 0; i < *in_buf_count; i++){
        munmap(in_bufs[i], in_buf_len[i]);
    }
deinit:
    close(*pxp_fd);
    return ret;
}

static void PXP_DeInit(int *pxp_fd, void **in_bufs, unsigned int *in_buf_len, unsigned int in_buf_count, void **out_bufs, unsigned int *out_buf_len, unsigned int out_buf_count){
    enum v4l2_buf_type t_out = V4L2_BUF_TYPE_VIDEO_OUTPUT;
    enum v4l2_buf_type t_cap = V4L2_BUF_TYPE_VIDEO_CAPTURE;

    ioctl(*pxp_fd, VIDIOC_STREAMOFF, &t_out);
    ioctl(*pxp_fd, VIDIOC_STREAMOFF, &t_cap);

    for(int i = 0; i < out_buf_count; i++){
        munmap(out_bufs[i], out_buf_len[i]);
    }

    for(int i = 0; i < in_buf_count; i++){
        munmap(in_bufs[i], in_buf_len[i]);
    }

    close(*pxp_fd);
    *pxp_fd = -1;
}

static int PXP_StartConvert(int pxp_fd, unsigned int buf_idx, unsigned int src_bytes, struct v4l2_buffer *input_vb, struct v4l2_buffer *output_vb){
    int ret = 0;

    // 转换一帧
    input_vb->type = V4L2_BUF_TYPE_VIDEO_OUTPUT;
    input_vb->memory = V4L2_MEMORY_MMAP;
    input_vb->index = buf_idx;
    input_vb->bytesused = src_bytes;
    ret = ioctl(pxp_fd, VIDIOC_QBUF, input_vb);
    if (ret < 0) {
        perror("pxp input queue buf failed");
        HubLog(HUB_LOG_ERROR, "pxp input queue buf failed", true, db);
        goto deinit;
    }

    // 等 PxP 算完
    output_vb->type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    output_vb->memory = V4L2_MEMORY_MMAP;
    ret = ioctl(pxp_fd, VIDIOC_DQBUF, output_vb);
    if (ret < 0) {
        perror("pxp output dequeue buf failed");
        HubLog(HUB_LOG_ERROR, "pxp output dequeue buf failed", true, db);
        goto deinit;
    }

deinit:
    return ret;
}

static int PXP_RestoreBufs(int pxp_fd, struct v4l2_buffer *input_vb, struct v4l2_buffer *output_vb){
    int ret = 0;
    // 用完把 CAPTURE 缓冲还给驱动
    output_vb->type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    output_vb->memory = V4L2_MEMORY_MMAP;
    ret = ioctl(pxp_fd, VIDIOC_QBUF, output_vb);
    if(ret < 0){
        HubLog(HUB_LOG_ERROR, "pxp output queue buf failed", true, db);
        HubLog(HUB_LOG_ERROR, "pxp output queue buf failed", true, db);
        goto deinit;
    }
    // 把用完的 OUTPUT 缓冲出队回收
    input_vb->type = V4L2_BUF_TYPE_VIDEO_OUTPUT;
    input_vb->memory = V4L2_MEMORY_MMAP;
    ret = ioctl(pxp_fd, VIDIOC_DQBUF, input_vb);
    if(ret < 0){
        HubLog(HUB_LOG_ERROR, "pxp input queue buf failed", true, db);
        HubLog(HUB_LOG_ERROR, "pxp input queue buf failed", true, db);
        goto deinit;
    }

deinit:
    return ret;
}

inline static int FFMPEG_PacketAlloc(AVPacket **pkt){ 
    *pkt = av_packet_alloc();
    if (!(*pkt)) {
        HubLog(HUB_LOG_ERROR, "av_packet_alloc failed", true, db);
        HubLog(HUB_LOG_ERROR, "av_packet_alloc failed", false, NULL);
        return -1;
    }
    return 0;
}

inline static void FFMPEG_PacketFree(AVPacket **pkt){
    av_packet_free(pkt);
}


static int FFMPEG_ConvertRGB565ToJPEG(uint32_t width, uint32_t height, uint8_t *src_data, AVPacket *pkt, int q_min, int q_max){
    int ret = 0;
    const AVCodec *codec;
    struct SwsContext *sws_ctx;
    AVCodecContext *ctx;
    AVFrame *src_frame, *yuv_frame;

    // 查找 MJPEG 编码器（单帧 JPEG 即用 MJPEG 编码器）
    codec = avcodec_find_encoder(AV_CODEC_ID_MJPEG);
    if (!codec) {
        HubLog(HUB_LOG_ERROR, "MJPEG encoder not found", true, db);
        HubLog(HUB_LOG_ERROR, "MJPEG encoder not found", false, NULL);
        goto deinit;
    }

    // 创建并配置编码器上下文
    ctx = avcodec_alloc_context3(codec);
    if (!ctx) {
        HubLog(HUB_LOG_ERROR, "avcodec_alloc_context3 failed", true, db);
        HubLog(HUB_LOG_ERROR, "avcodec_alloc_context3 failed", false, NULL);
        goto deinit;
    }
    ctx->width = (int)width;
    ctx->height = (int)height;
    ctx->time_base = (AVRational){1, 25};
    ctx->framerate = (AVRational){25, 1};
    ctx->pix_fmt = AV_PIX_FMT_YUV422P;
    ctx->color_range = AVCOL_RANGE_JPEG;
    ctx->qmin = q_min;
    ctx->qmax = q_max;

    ret = avcodec_open2(ctx, codec, NULL);
    if (ret < 0) {
        HubLog(HUB_LOG_ERROR, "avcodec_open2 failed", true, db);
        HubLog(HUB_LOG_ERROR, "avcodec_open2 failed", false, NULL);
        goto deinit1;
    }

    // 创建 RGB565 源帧包装（直接指向 rgb565_buf，不拷贝像素）
    src_frame = av_frame_alloc();
    if (!src_frame) {
        ret = -1;
        HubLog(HUB_LOG_ERROR, "av_frame_alloc failed", true, db);
        HubLog(HUB_LOG_ERROR, "av_frame_alloc failed", false, NULL);
        goto deinit1;
    }
    src_frame->format = AV_PIX_FMT_RGB565;
    src_frame->width = width;
    src_frame->height = height;
    ret = av_image_fill_arrays(src_frame->data, src_frame->linesize, src_data, AV_PIX_FMT_RGB565, width, height, 1);
    if(ret < 0){
        HubLog(HUB_LOG_ERROR, "av_image_fill_arrays failed", true, db);
        HubLog(HUB_LOG_ERROR, "av_image_fill_arrays failed", false, NULL);
        goto deinit2;
    }

    // 创建编码器所需的 YUV 目标帧并分配内存
    yuv_frame = av_frame_alloc();
    if (!yuv_frame) {
        ret = -1;
        HubLog(HUB_LOG_ERROR, "av_frame_alloc failed", true, db);
        HubLog(HUB_LOG_ERROR, "av_frame_alloc failed", false, NULL);
        goto deinit2;
    }
    yuv_frame->format = ctx->pix_fmt;
    yuv_frame->width = width;
    yuv_frame->height = height;
    ret = av_frame_get_buffer(yuv_frame, 32);
    if (ret < 0) {
        HubLog(HUB_LOG_ERROR, "av_frame_get_buffer failed", true, db);
        HubLog(HUB_LOG_ERROR, "av_frame_get_buffer failed", false, NULL);
        goto deinit3;
    }

    // 创建 swscale 上下文并执行 RGB565 -> YUV 转换
    sws_ctx = sws_getContext(width, height, AV_PIX_FMT_RGB565, width, height, ctx->pix_fmt, SWS_BILINEAR, NULL, NULL, NULL);
    if (!sws_ctx) {
        fprintf(stderr, "sws_getContext failed\n");
        goto deinit3;
    }
    sws_scale(sws_ctx, (const uint8_t *const *)src_frame->data, src_frame->linesize, 0, height, yuv_frame->data, yuv_frame->linesize);
    yuv_frame->pts = 0;

    // 送入编码器并接收 JPEG 包
    ret = avcodec_send_frame(ctx, yuv_frame);
    if (ret < 0) {
        HubLog(HUB_LOG_ERROR, "avcodec_send_frame failed", true, db);
        HubLog(HUB_LOG_ERROR, "avcodec_send_frame failed", false, NULL);
        goto deinit4;
    }

    ret = avcodec_receive_packet(ctx, pkt);
    if (ret < 0) {
        HubLog(HUB_LOG_ERROR, "avcodec_receive_packet failed", true, db);
        HubLog(HUB_LOG_ERROR, "avcodec_receive_packet failed", false, NULL);
        goto deinit4;
    }

    return 0;

deinit4:
    sws_freeContext(sws_ctx);
deinit3:
    av_frame_free(&yuv_frame);
deinit2:
    av_frame_free(&src_frame);
deinit1:
    avcodec_free_context(&ctx);
deinit: 
    return ret;
}

void *Camera_Thread(void *arg){
    char *path_name = (char *)arg;
    int epoll_fd = epoll_create1(0);
    struct epoll_event event;
    struct epoll_event events[1];
    int nfds;
    int camera_fd = -1, lcd_fd = -1, pxp_fd = -1, ret = 0;
    struct v4l2_requestbuffers rb = {0};
    struct v4l2_buffer pxp_input_vb = {0}, pxp_output_vb = {0};
    struct v4l2_buffer buf = {0};
    // struct v4l2_fmtdesc fmtdesc = {0};
    // struct v4l2_frmsizeenum fsenum = {0};
    void *bufs[CAMERA_BUFFER_NUM], *pxp_src_buf[PXP_BUFFER_NUM], *pxp_dest_buf[PXP_BUFFER_NUM];
    unsigned int bufs_length[CAMERA_BUFFER_NUM], pxp_src_buf_length[PXP_BUFFER_NUM], pxp_dest_buf_length[PXP_BUFFER_NUM];
    unsigned int pxp_src_buf_count, pxp_dest_buf_count;
    int type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    static struct fb_fix_screeninfo fix;	/* Current fix */
    static struct fb_var_screeninfo var;	/* Current var */
    unsigned char *fb_base = NULL, *pNextBuffer;
    int fb_buf_index = 0;
    unsigned int screen_size;
    PicFmt_t pxp_src_fmt, pxp_dest_fmt;
    AVPacket *pkt;
    int mode = atomic_load(&g_Camera_Mode);

    ret = CameraInit(&camera_fd, &rb, bufs, bufs_length, SCREEN_WIDTH, SCREEN_HEIGHT, V4L2_PIX_FMT_RGB565);
    if(ret < 0){
        HubLog(HUB_LOG_ERROR, "camera init failed", true, db);
        goto deinit;
    }

    if(mode == VIDEOD_PARAM_DISPLAY_MODE){
        ret = LCDRGB565_Init(&lcd_fd, &fb_base, &var, &fix, &screen_size);
        if(ret < 0){
            HubLog(HUB_LOG_ERROR, "lcd init failed", true, db);
            goto deinit1;
        }
        // printf("fix.line_length = %d, fix.smem_len = %d, var.yres_virtual = %d, var.xres * (var.bits_per_pixel / 8) = %d\r\n",
        //             fix.line_length, fix.smem_len, var.yres_virtual, var.xres * (var.bits_per_pixel / 8));
    }

    if (epoll_fd == -1) {
        perror("epoll_create");
        HubLog(HUB_LOG_ERROR, "Failed to create epoll_fd", true, db);
        ret = epoll_fd;
        goto deinit;
    }

    event.events = EPOLLIN;
    event.data.fd = camera_fd;  // fd 是需要监视的文件描述符
    ret = epoll_ctl(epoll_fd, EPOLL_CTL_ADD, camera_fd, &event);
    if(ret < 0){
        perror("epoll_ctl");
        HubLog(HUB_LOG_ERROR, "epoll_ctl", true, db);
        goto deinit;
    }

    ret = ioctl(camera_fd, VIDIOC_STREAMON, &type);
    if (ret < 0)
    {
        perror("Unable to start capture");
        HubLog(HUB_LOG_ERROR, "camera start capture failed", true, db);
        goto deinit;
    }

    while(!g_camera_thread_quit){
        // printf("!g_camera_thread_quit\r\n");
        nfds = epoll_wait(epoll_fd, events, ARRAYSIZE(events), 200);
        if(nfds < 0)
            continue;

        for (int i = 0; i < nfds; i++) {
            if ((events[i].events & EPOLLIN) && camera_fd == events[i].data.fd) {
                buf.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
                buf.memory = V4L2_MEMORY_MMAP;
                ret = ioctl(camera_fd, VIDIOC_DQBUF, &buf);
                if (ret < 0) {
                    perror("Unable to dequeue buffer");
                    HubLog(HUB_LOG_ERROR, "camera dequeue buffer failed", true, db);
                }
                
                if(mode == VIDEOD_PARAM_DISPLAY_MODE){
                    /* get buffer */
                    pNextBuffer = fb_base + fb_buf_index * screen_size;
                    // printf("fb_buf_index = %d, pNextBuffer = 0x%X\r\n", fb_buf_index, pNextBuffer);

                    // /* set buffer */
                    // memcpy(pNextBuffer, bufs[buf.index], buf.bytesused);
                    unsigned char *base = pNextBuffer;
                    unsigned char *start = bufs[buf.index];
                    for (int j = 0; j < SCREEN_HEIGHT; j++) {
                        memcpy(base, start, fix.line_length); //RGB565 一个像素占 2 个字节
                        base += fix.line_length; //LCD 显示指向下一行
                        start += fix.line_length;//指向下一行数据
                    }

                    /* switch buffer */
                    var.yoffset = fb_buf_index * var.yres;
                    ret = ioctl(lcd_fd, FBIOPAN_DISPLAY, &var);
                    if(ret < 0){
                        HubLog(HUB_LOG_ERROR, "lcd pan display failed", true, db);
                        HubLog(HUB_LOG_ERROR, "lcd pan display failed", false, NULL);
                    }

                    ret = ioctl(lcd_fd, FBIO_WAITFORVSYNC, &ret);    // 旧的驱动一般需要这一步
                    if(ret < 0){
                        HubLog(HUB_LOG_ERROR, "lcd wait for sync failed", true, db);
                        HubLog(HUB_LOG_ERROR, "lcd wait for sync failed", false, NULL);
                    }

                    fb_buf_index = !fb_buf_index;
                }
                if(atomic_load(&g_Camera_Mode) == VIDEOD_PARAM_CAPTURE_LOCAL_MODE){
                    // pxp_src_fmt.width = SCREEN_WIDTH;
                    // pxp_src_fmt.height = SCREEN_HEIGHT;
                    // pxp_src_fmt.pixelformat = V4L2_PIX_FMT_RGB565;
                    // pxp_dest_fmt.width = SCREEN_WIDTH;
                    // pxp_dest_fmt.height = SCREEN_HEIGHT;
                    // pxp_dest_fmt.pixelformat = V4L2_PIX_FMT_UYVY;
                    // pxp_src_buf_count = PXP_BUFFER_NUM;
                    // pxp_dest_buf_count = PXP_BUFFER_NUM;
                    // ret = PXP_Init(&pxp_fd, &pxp_src_fmt, &pxp_dest_fmt, pxp_src_buf, pxp_src_buf_length, &pxp_src_buf_count, 
                    //                 pxp_dest_buf, pxp_dest_buf_length, &pxp_dest_buf_count);
                    // if(ret < 0){
                    //     HubLog(HUB_LOG_ERROR, "pxp init failed", true, db);
                    //     HubLog(HUB_LOG_ERROR, "pxp init failed", false, NULL);
                    //     goto deinit1;
                    // }

                    // // PXP 转换
                    // ret = PXP_StartConvert(pxp_fd, bufs[buf.index], buf.bytesused, pxp_src_buf, &pxp_input_vb, &pxp_output_vb);
                    // if(ret < 0){
                    //     HubLog(HUB_LOG_ERROR, "pxp convert failed", true, db);
                    //     HubLog(HUB_LOG_ERROR, "pxp convert failed", false, NULL);
                    // }

                    // ret = PXP_RestoreBufs(pxp_fd, &pxp_input_vb, &pxp_output_vb);
                    // if(ret < 0){
                    //     HubLog(HUB_LOG_ERROR, "pxp restore bufs failed", true, db);
                    //     HubLog(HUB_LOG_ERROR, "pxp restore bufs failed", false, NULL);
                    // }
                    // printf("VIDEOD_PARAM_CAPTURE_SCREEN\r\n");
                    ret = FFMPEG_PacketAlloc(&pkt);
                    if(ret >= 0){
                        ret = FFMPEG_ConvertRGB565ToJPEG(SCREEN_WIDTH, SCREEN_HEIGHT, bufs[buf.index], pkt, 2, 8);
                        if(ret < 0){
                            HubLog(HUB_LOG_ERROR, "FFMPEG_ConvertToJPEG failed", true, db);
                            HubLog(HUB_LOG_ERROR, "FFMPEG_ConvertToJPEG failed", false, NULL);
                        }
                        // // 写出 JPEG（pkt->data 即 JPEG 数据，pkt->size 为字节数）
                        // FILE *fp = fopen("out.jpg", "wb");
                        // if (fp) {
                        //     fwrite(pkt->data, 1, (size_t)pkt->size, fp);
                        //     fclose(fp);
                        //     printf("Saved out.jpg, size = %d bytes\n", pkt->size);
                        // }
                        int fd_file = open(path_name, O_WRONLY | O_CREAT | O_TRUNC, 0666);
                        if (fd_file < 0) {
                            HubLog(HUB_LOG_ERROR, "camera capture creat file failed", true, db);
                            HubLog(HUB_LOG_ERROR, "camera capture creat file failed", false, NULL);
                        }
                        else{
                            write(fd_file, pkt->data, pkt->size);
                            close(fd_file);
                            HubLog(HUB_LOG_INFO, "Camera capture full screen ok", false, NULL);
                        }
                        FFMPEG_PacketFree(&pkt);
                    }

                    // PXP_DeInit(&pxp_fd, pxp_src_buf, pxp_src_buf_length, pxp_src_buf_count, 
                    //             pxp_dest_buf, pxp_dest_buf_length, pxp_dest_buf_count);

                    // 如果只是因为需要拍照所以开启的线程，就自动退出
                    if(mode == VIDEOD_PARAM_DISPLAY_MODE)
                        atomic_store(&g_Camera_Mode, VIDEOD_PARAM_DISPLAY_MODE);
                    else
                        g_camera_thread_quit = 1;
                }
                else if(atomic_load(&g_Camera_Mode) == VIDEOD_PARAM_CAPTURE_HIGH_Q_MODE){
                    // printf("VIDEOD_PARAM_CAPTURE_HIGH_Q\r\n");
                    ret = FFMPEG_PacketAlloc(&pkt);
                    if(ret >= 0){
                        ret = FFMPEG_ConvertRGB565ToJPEG(SCREEN_WIDTH, SCREEN_HEIGHT, bufs[buf.index], pkt, 10, 25);
                        if(ret < 0){
                            HubLog(HUB_LOG_ERROR, "FFMPEG_ConvertToJPEG failed", true, db);
                            HubLog(HUB_LOG_ERROR, "FFMPEG_ConvertToJPEG failed", false, NULL);
                        }
                        int fd_file = open(path_name, O_WRONLY | O_CREAT | O_TRUNC, 0666);
                        if (fd_file < 0) {
                            HubLog(HUB_LOG_ERROR, "camera capture creat file failed", true, db);
                            HubLog(HUB_LOG_ERROR, "camera capture creat file failed", false, NULL);
                        }
                        else{
                            write(fd_file, pkt->data, pkt->size);
                            close(fd_file);
                            HubLog(HUB_LOG_INFO, "Camera capture high q ok", false, NULL);
                        }
                        FFMPEG_PacketFree(&pkt);

                        ret = CJson_SocketSend(VIDEOD_CAMERA_OBJECT_NAME, path_name, 0, true, video_socket_fd, HUBCORE_SOCKET_PATHNAME);
                        if(ret < 0)
                            HubLog(HUB_LOG_ERROR, "CJson_SocketSend error", true, db);
                    }

                    // 如果只是因为需要拍照所以开启的线程，就自动退出
                    if(mode == VIDEOD_PARAM_DISPLAY_MODE)
                        atomic_store(&g_Camera_Mode, VIDEOD_PARAM_DISPLAY_MODE);
                    else
                        g_camera_thread_quit = 1;
                }

                ret = ioctl(camera_fd, VIDIOC_QBUF, &buf);
                if (ret < 0) {
                    perror("Unable to queue buffer");
                    HubLog(HUB_LOG_ERROR, "camera queue buffer failed", true, db);
                }
            }
        }

        if((atomic_load(&g_Camera_Status) == VIDEOD_PARAM_STOP))
            g_camera_thread_quit = 1;
    }

deinit2:
    // PXP_DeInit(&pxp_fd, pxp_src_buf, pxp_src_buf_length, pxp_src_buf_count, pxp_dest_buf, pxp_dest_buf_length, pxp_dest_buf_count);
deinit1:
    if(camera_fd >= 0){
        ret = ioctl(camera_fd, VIDIOC_STREAMOFF, &type);
        if(ret < 0)
            HubLog(HUB_LOG_ERROR, "camera stop failed", true, db);
        for(unsigned int i = 0; i < rb.count; i++)
            munmap(bufs[i], bufs_length[i]);
        close(camera_fd);
    }
deinit:
    if(lcd_fd >= 0)
        close (lcd_fd);
    if(fb_base)
        munmap(fb_base , fix.smem_len);

    atomic_store(&g_Camera_Status, VIDEOD_PARAM_STOP);
    atomic_store(&g_Camera_Mode, 0);
    g_camera_thread_quit = 1;

    HubLog(HUB_LOG_WARN, "videod camera thread exit", false, NULL);
    HubLog(HUB_LOG_WARN, "videod camera thread exit", true, db);

    return((void *)ret);
}

/* miniaudio 播放回调：看 g_Video_Status 决定暂停/停止或正常从 RingBuffer_t 读 PCM */
static void On_VideoPlayAudio(ma_device *pDevice, void *pOutput, const void *pInput, ma_uint32 frameCount) {
    (void)pInput;
    VP_AudioCtx_t *actx = (VP_AudioCtx_t *)pDevice->pUserData;
    if (!actx || !pOutput || frameCount == 0) {
        return;
    }

    size_t need_bytes = (size_t)frameCount * VIDEO_FRAME_BYTES;

    int v_status = atomic_load(&g_Video_Status);
    if (g_video_thread_quit || v_status == VIDEOD_PARAM_PAUSE || v_status == VIDEOD_PARAM_STOP) {
        memset(pOutput, 0, need_bytes);
        return;
    }

    pthread_mutex_lock(&actx->rb.mtx);
    size_t got = rb_read(&actx->rb, (uint8_t *)pOutput, need_bytes);
    actx->played_bytes += got;
    pthread_mutex_unlock(&actx->rb.mtx);

    if (got < need_bytes) {
        memset((uint8_t *)pOutput + got, 0, need_bytes - got);
    }
}

/* 外部线程调用：请求跳转到 target_sec（秒） */
int VideoPlay_SeekSec(int target_sec) {
    if (target_sec < 0) {
        target_sec = 0;
    }
    int64_t target_us = (int64_t)((int64_t)target_sec * AV_TIME_BASE);
    atomic_store(&g_Video_Seek_Target_Us, target_us);
    atomic_store(&g_Video_Seek_Pending, true);
    return 0;
}

/*
 * 根据视频文件路径生成封面路径，并自动确保封面子目录存在。
 * 示例：
 *   path_name = "/root/video/video1.mp4" -> out_cover = "/root/video/video_cover/video1.jpg"
 *   path_name = "video1.mp4"             -> out_cover = "video_cover/video1.jpg"
 * 返回值：0 成功，-1 失败（参数非法、路径过长或创建目录失败）
 */
static int Build_VideoCoverPath(const char *path_name, char *out_cover, size_t out_size) {
    if (!path_name || !out_cover || out_size == 0 || path_name[0] == '\0') {
        return -1;
    }

    /* 1. 查找最后一个 '/'，分离目录与文件名 */
    const char *slash = strrchr(path_name, '/');
    const char *filename = slash ? (slash + 1) : path_name;
    if (filename[0] == '\0') {
        return -1; /* 传入的是以 '/' 结尾的目录，不是文件 */
    }

    /* 2. 查找文件名中最后一个 '.'，去掉原扩展名 */
    const char *dot = strrchr(filename, '.');
    size_t stem_len = (dot && dot != filename) ? (size_t)(dot - filename) : strlen(filename);

    /* 3. 先拼接并确保封面目录存在："<dir>/video_cover" 或 "video_cover" */
    char cover_dir[512];
    int dir_n = 0;
    if (slash) {
        size_t dir_len = (size_t)(slash - path_name); /* 不含末尾 '/' */
        if (dir_len == 0) {
            /* 根目录下的文件，如 "/video1.mp4" -> "/video_cover" */
            dir_n = snprintf(cover_dir, sizeof(cover_dir), "/%s", VIDEO_THUMB_SUBDIR);
        } else {
            dir_n = snprintf(cover_dir, sizeof(cover_dir), "%.*s/%s",
                             (int)dir_len, path_name, VIDEO_THUMB_SUBDIR);
        }
    } else {
        /* 无目录前缀，如 "video1.mp4" -> "video_cover" */
        dir_n = snprintf(cover_dir, sizeof(cover_dir), "%s", VIDEO_THUMB_SUBDIR);
    }

    if (dir_n < 0 || (size_t)dir_n >= sizeof(cover_dir)) {
        return -1;
    }

    if (mkdir(cover_dir, 0755) < 0 && errno != EEXIST) {
        return -1;
    }

    /* 4. 拼接最终封面文件路径："<cover_dir>/<stem>.jpg" */
    int path_n = snprintf(out_cover, out_size, "%s/%.*s.jpg",
                          cover_dir, (int)stem_len, filename);
    if (path_n < 0 || (size_t)path_n >= out_size) {
        return -1;
    }

    return 0;
}

static int Save_FrameAsJpeg(const AVFrame *frame, const char *out_path) {
    if (!frame || !out_path) return -1;

    int ret = -1;
    const AVCodec *jpeg_codec = avcodec_find_encoder(AV_CODEC_ID_MJPEG);
    if (!jpeg_codec) return -1;

    AVCodecContext *jpeg_ctx = avcodec_alloc_context3(jpeg_codec);
    if (!jpeg_ctx) return -1;

    jpeg_ctx->pix_fmt     = AV_PIX_FMT_YUV420P;
    jpeg_ctx->color_range = AVCOL_RANGE_JPEG;
    jpeg_ctx->width       = frame->width;
    jpeg_ctx->height      = frame->height;
    jpeg_ctx->time_base   = (AVRational){1, 25};

    struct SwsContext *sws = NULL;
    AVFrame *yuv_frame = NULL;
    AVPacket *enc_pkt = NULL;

    if (avcodec_open2(jpeg_ctx, jpeg_codec, NULL) < 0) goto end;

    yuv_frame = av_frame_alloc();
    enc_pkt = av_packet_alloc();
    if (!yuv_frame || !enc_pkt) goto end;

    yuv_frame->format      = jpeg_ctx->pix_fmt;
    yuv_frame->color_range = jpeg_ctx->color_range;
    yuv_frame->width       = jpeg_ctx->width;
    yuv_frame->height      = jpeg_ctx->height;
    if (av_frame_get_buffer(yuv_frame, 32) < 0) goto end;

    sws = sws_getContext(frame->width, frame->height, (enum AVPixelFormat)frame->format,
                         jpeg_ctx->width, jpeg_ctx->height, jpeg_ctx->pix_fmt,
                         SWS_BILINEAR, NULL, NULL, NULL);
    if (!sws) goto end;

    sws_scale(sws, (const uint8_t *const *)frame->data, frame->linesize,
              0, frame->height, yuv_frame->data, yuv_frame->linesize);

    if (avcodec_send_frame(jpeg_ctx, yuv_frame) == 0 &&
        avcodec_receive_packet(jpeg_ctx, enc_pkt) == 0) {
        FILE *fp = fopen(out_path, "wb");
        if (fp) {
            fwrite(enc_pkt->data, 1, (size_t)enc_pkt->size, fp);
            fclose(fp);
            ret = 0;
        }
    }

end:
    av_packet_free(&enc_pkt);
    av_frame_free(&yuv_frame);
    if (sws) sws_freeContext(sws);
    avcodec_free_context(&jpeg_ctx);
    return ret;
}

/* 视频播放线程：单函数完成解封装、音视频解码、音频入 RingBuffer、视频同步刷屏与资源释放 */
void *VideoPlay_Thread(void *arg) {
    char *path_name = (char *)arg;
    int ret = 0;

    AVFormatContext *fmt_ctx = NULL;
    int v_idx = -1, a_idx = -1;

    const AVCodec *v_codec = NULL, *a_codec = NULL;
    AVCodecContext *v_ctx = NULL, *a_ctx = NULL;

    /* PxP 硬件转码相关变量 */
    int pxp_fd = -1;
    PicFmt_t pxp_src_fmt = {0}, pxp_dest_fmt = {0};
    void *pxp_in_bufs[PXP_BUFFER_NUM] = {0};
    void *pxp_out_bufs[PXP_BUFFER_NUM] = {0};
    unsigned int pxp_in_len[PXP_BUFFER_NUM] = {0};
    unsigned int pxp_out_len[PXP_BUFFER_NUM] = {0};
    unsigned int pxp_in_cnt = PXP_BUFFER_NUM;
    unsigned int pxp_out_cnt = PXP_BUFFER_NUM;
    struct v4l2_buffer pxp_in_vb = {0}, pxp_out_vb = {0};
    unsigned int pxp_in_fourcc = 0;
    unsigned int pxp_pack_bytes = 0;
    bool pxp_inited = false;
    unsigned int pxp_buf_idx = 0;

    struct SwsContext *sws_ctx = NULL;
    uint8_t *rgb_buf = NULL;
    enum AVPixelFormat dst_fmt = AV_PIX_FMT_RGB565LE;
    int dst_w = 0, dst_h = 0;

    SwrContext *swr_ctx = NULL;
    uint8_t *pcm_tmp = NULL;
    int pcm_tmp_cap = 0;

    AVPacket *pkt = NULL;
    AVFrame *v_frame = NULL, *a_frame = NULL;

    VP_AudioCtx_t actx;
    memset(&actx, 0, sizeof(actx));
    pthread_mutex_init(&actx.rb.mtx, NULL);

    ma_context ma_ctx;
    ma_device_id dev_id = {0};
    ma_device_config ma_cfg;
    ma_device ma_dev;
    bool ma_ctx_inited = false;
    bool ma_dev_inited = false;

    int lcd_fd = -1;
    unsigned char *fb_base = NULL;
    struct fb_var_screeninfo var = {0};
    struct fb_fix_screeninfo fix = {0};
    unsigned int screen_size = 0;
    int fb_buf_index = 0;
    bool audio_eof;

    bool fb_cleared[2] = { false, false };

    /* 1. 初始化音频环形缓冲区（1 秒容量） */
    if (rb_init(&actx.rb, (size_t)VIDEO_OUT_SAMPLE_RATE * VIDEO_FRAME_BYTES) < 0) {
        ret = -1;
        HubLog(HUB_LOG_ERROR, "video play rb_init failed", true, db);
        HubLog(HUB_LOG_ERROR, "video play rb_init failed", false, NULL);
        goto deinit_mutex;
    }

    /* 2. 初始化 LCD RGB565 显示 */
    ret = LCDRGB565_Init(&lcd_fd, &fb_base, &var, &fix, &screen_size);
    if (ret < 0) {
        HubLog(HUB_LOG_ERROR, "video play lcd init failed", true, db);
        HubLog(HUB_LOG_ERROR, "video play lcd init failed", false, NULL);
        goto deinit_rb;
    }

    /* 有效窗口矩形（同时夹逼到实际屏幕尺寸内，防止越界） */
    int win_x = VIDEO_WIN_X;
    int win_y = VIDEO_WIN_Y;
    int win_w = VIDEO_WIN_W;
    int win_h = VIDEO_WIN_H;
    if (win_x < 0) {
        win_w += win_x;
        win_x = 0;
    }
    if (win_y < 0) {
        win_h += win_y;
        win_y = 0;
    }
    if (var.xres > 0 && win_x + win_w > (int)var.xres) {
        win_w = (int)var.xres - win_x;
    }
    if (var.yres > 0 && win_y + win_h > (int)var.yres) {
        win_h = (int)var.yres - win_y;
    }
    if (win_w <= 0 || win_h <= 0) {
        ret = -1;
        HubLog(HUB_LOG_ERROR, "invalid video display window rect", true, db);
        HubLog(HUB_LOG_ERROR, "invalid video display window rect", false, NULL);
        goto deinit_lcd;
    }

    /* 3. 打开视频文件并查找音视频流 */
    ret = avformat_open_input(&fmt_ctx, path_name, NULL, NULL);
    if (ret < 0) {
        HubLog(HUB_LOG_ERROR, "avformat_open_input failed", true, db);
        HubLog(HUB_LOG_ERROR, "avformat_open_input failed", false, NULL);
        goto deinit_lcd;
    }

    ret = avformat_find_stream_info(fmt_ctx, NULL);
    if (ret < 0) {
        HubLog(HUB_LOG_ERROR, "avformat_find_stream_info failed", true, db);
        HubLog(HUB_LOG_ERROR, "avformat_find_stream_info failed", false, NULL);
        goto deinit_fmt;
    }

    double video_duration_sec = 0.0;

    /* 1. 优先读取容器总时长（单位：AV_TIME_BASE，通常为微秒） */
    if (fmt_ctx->duration != AV_NOPTS_VALUE && fmt_ctx->duration > 0) {
        video_duration_sec = (double)fmt_ctx->duration / (double)AV_TIME_BASE;
    } else {
        /* 2. 容器头缺失 duration 时（如部分流、裸流或损坏索引），回退到视频流/音频流 duration */
        int ref_idx = (v_idx >= 0) ? v_idx : a_idx;
        if (ref_idx >= 0) {
            AVStream *st = fmt_ctx->streams[ref_idx];
            if (st->duration != AV_NOPTS_VALUE && st->duration > 0) {
                video_duration_sec = (double)st->duration * av_q2d(st->time_base);
            }
        }
    }

    for (unsigned int i = 0; i < fmt_ctx->nb_streams; i++) {
        enum AVMediaType t = fmt_ctx->streams[i]->codecpar->codec_type;
        if (t == AVMEDIA_TYPE_VIDEO && v_idx < 0) {
            v_idx = (int)i;
        } else if (t == AVMEDIA_TYPE_AUDIO && a_idx < 0) {
            a_idx = (int)i;
        }
    }
    if (v_idx < 0 && a_idx < 0) {
        ret = -1;
        HubLog(HUB_LOG_ERROR, "no audio or video stream found", true, db);
        HubLog(HUB_LOG_ERROR, "no audio or video stream found", false, NULL);
        goto deinit_fmt;
    }

    /* 4. 初始化视频解码器与 sws（转 RGB565 适配 LCD） */
    if (v_idx >= 0) {
        AVCodecParameters *v_par = fmt_ctx->streams[v_idx]->codecpar;
        v_codec = avcodec_find_decoder(v_par->codec_id);
        if (!v_codec) {
            ret = -1;
            HubLog(HUB_LOG_ERROR, "video decoder not found", true, db);
            HubLog(HUB_LOG_ERROR, "video decoder not found", false, NULL);
            goto deinit_fmt;
        }

        v_ctx = avcodec_alloc_context3(v_codec);
        if (!v_ctx) {
            ret = -1;
            HubLog(HUB_LOG_ERROR, "alloc video codec ctx failed", true, db);
            HubLog(HUB_LOG_ERROR, "alloc video codec ctx failed", false, NULL);
            goto deinit_fmt;
        }

        ret = avcodec_parameters_to_context(v_ctx, v_par);
        if (ret < 0) {
            HubLog(HUB_LOG_ERROR, "video parameters_to_context failed", true, db);
            HubLog(HUB_LOG_ERROR, "video parameters_to_context failed", false, NULL);
            goto deinit_vdec;
        }

        v_ctx->thread_count = 2;
        ret = avcodec_open2(v_ctx, v_codec, NULL);
        if (ret < 0) {
            HubLog(HUB_LOG_ERROR, "avcodec_open2(video) failed", true, db);
            HubLog(HUB_LOG_ERROR, "avcodec_open2(video) failed", false, NULL);
            goto deinit_vdec;
        }

        // dst_w = v_ctx->width;
        // dst_h = v_ctx->height;
        // if (var.xres > 0 && (uint32_t)dst_w > var.xres) dst_w = (int)var.xres;
        // if (var.yres > 0 && (uint32_t)dst_h > var.yres) dst_h = (int)var.yres;

        int src_w = v_ctx->width;
        int src_h = v_ctx->height;

        if (src_w > 0 && src_h > 0 && win_w > 0 && win_h > 0) {
            /* 若原视频小于窗口，按需决定是否“只缩小不放大”：
             * 当前逻辑是“超出窗口才等比缩小，小于窗口保持原尺寸”；
             * 若希望“小视频也等比放大填满窗口一边”，把下面两行 if 去掉即可 */
            if (src_w <= win_w && src_h <= win_h) {
                dst_w = src_w;
                dst_h = src_h;
            } else if ((int64_t)src_w * win_h > (int64_t)win_w * src_h) {
                /* 视频更“宽”：以窗口宽度 win_w 为基准等比算高度 */
                dst_w = win_w;
                dst_h = (int)(((int64_t)win_w * src_h + src_w / 2) / src_w);
            } else {
                /* 视频更“高”或宽高比一致：以窗口高度 win_h 为基准等比算宽度 */
                dst_h = win_h;
                dst_w = (int)(((int64_t)win_h * src_w + src_h / 2) / src_h);
            }

            /* 偶数对齐，避免部分硬件缩放器（如 PxP）或色度子采样出现奇数宽高异常 */
            dst_w &= ~1;
            dst_h &= ~1;
            if (dst_w < 2) dst_w = 2;
            if (dst_h < 2) dst_h = 2;
            if (dst_w > win_w) dst_w = win_w;
            if (dst_h > win_h) dst_h = win_h;
        } else {
            dst_w = win_w;
            dst_h = win_h;
        }

        sws_ctx = sws_getContext(v_ctx->width, v_ctx->height, v_ctx->pix_fmt,
                                 dst_w, dst_h, dst_fmt,
                                 SWS_BILINEAR, NULL, NULL, NULL);
        if (!sws_ctx) {
            ret = -1;
            HubLog(HUB_LOG_ERROR, "sws_getContext failed", true, db);
            HubLog(HUB_LOG_ERROR, "sws_getContext failed", false, NULL);
            goto deinit_vdec;
        }

        int rgb_sz = av_image_get_buffer_size(dst_fmt, dst_w, dst_h, 1);
        rgb_buf = (uint8_t *)av_malloc((size_t)rgb_sz);
        if (!rgb_buf) {
            ret = -1;
            HubLog(HUB_LOG_ERROR, "alloc rgb_buf failed", true, db);
            HubLog(HUB_LOG_ERROR, "alloc rgb_buf failed", false, NULL);
            goto deinit_sws;
        }

        int fw = v_ctx->width;
        int fh = v_ctx->height;
        switch (v_ctx->pix_fmt) {
            case AV_PIX_FMT_BGR0:
                pxp_in_fourcc = v4l2_fourcc('X', 'R', '2', '4');
                pxp_pack_bytes = (unsigned int)(fw * fh * 4);
                break;
            case AV_PIX_FMT_RGB565LE:
                pxp_in_fourcc = v4l2_fourcc('R', 'G', 'B', 'P');
                pxp_pack_bytes = (unsigned int)(fw * fh * 2);
                break;
            case AV_PIX_FMT_RGB555LE:
                pxp_in_fourcc = v4l2_fourcc('R', 'G', 'B', 'O');
                pxp_pack_bytes = (unsigned int)(fw * fh * 2);
                break;
            case AV_PIX_FMT_RGB444LE:
                pxp_in_fourcc = v4l2_fourcc('R', '4', '4', '4');
                pxp_pack_bytes = (unsigned int)(fw * fh * 2);
                break;
            case AV_PIX_FMT_UYVY422:
                pxp_in_fourcc = v4l2_fourcc('U', 'Y', 'V', 'Y');
                pxp_pack_bytes = (unsigned int)(fw * fh * 2);
                break;
            case AV_PIX_FMT_YUYV422:
                pxp_in_fourcc = v4l2_fourcc('Y', 'U', 'Y', 'V');
                pxp_pack_bytes = (unsigned int)(fw * fh * 2);
                break;
            case AV_PIX_FMT_YVYU422:
                pxp_in_fourcc = v4l2_fourcc('Y', 'V', 'Y', 'U');
                pxp_pack_bytes = (unsigned int)(fw * fh * 2);
                break;
            case AV_PIX_FMT_GRAY8:
                pxp_in_fourcc = v4l2_fourcc('G', 'R', 'E', 'Y');
                pxp_pack_bytes = (unsigned int)(fw * fh);
                break;
            case AV_PIX_FMT_NV16:
                pxp_in_fourcc = v4l2_fourcc('N', 'V', '1', '6');
                pxp_pack_bytes = (unsigned int)(fw * fh * 2);
                break;
            case AV_PIX_FMT_NV12:
                pxp_in_fourcc = v4l2_fourcc('N', 'V', '1', '2');
                pxp_pack_bytes = (unsigned int)(fw * fh * 3 / 2);
                break;
            case AV_PIX_FMT_NV21:
                pxp_in_fourcc = v4l2_fourcc('N', 'V', '2', '1');
                pxp_pack_bytes = (unsigned int)(fw * fh * 3 / 2);
                break;
            case AV_PIX_FMT_YUV422P:
            case AV_PIX_FMT_YUVJ422P:
                pxp_in_fourcc = v4l2_fourcc('4', '2', '2', 'P');
                pxp_pack_bytes = (unsigned int)(fw * fh * 2);
                break;
            case AV_PIX_FMT_YUV420P:
            case AV_PIX_FMT_YUVJ420P:
                pxp_in_fourcc = v4l2_fourcc('Y', 'U', '1', '2');
                pxp_pack_bytes = (unsigned int)(fw * fh * 3 / 2);
                break;
            default:
                pxp_in_fourcc = 0;
                break;
        }

        if (pxp_in_fourcc != 0 && pxp_pack_bytes > 0) {
            pxp_src_fmt.width = (uint32_t)fw;
            pxp_src_fmt.height = (uint32_t)fh;
            pxp_src_fmt.pixelformat = pxp_in_fourcc;

            pxp_dest_fmt.width = (uint32_t)dst_w;
            pxp_dest_fmt.height = (uint32_t)dst_h;
            pxp_dest_fmt.pixelformat = v4l2_fourcc('R', 'G', 'B', 'P');

            if (PXP_Init(&pxp_fd, &pxp_src_fmt, &pxp_dest_fmt,
                            pxp_in_bufs, pxp_in_len, &pxp_in_cnt,
                            pxp_out_bufs, pxp_out_len, &pxp_out_cnt) == 0) {
                pxp_inited = true;
            } else {
                HubLog(HUB_LOG_WARN, "video play PXP_Init failed, fallback to sws", true, db);
            }
        }
    }

    /* 5. 初始化音频解码器、重采样器与 miniaudio 播放设备 */
    if (a_idx >= 0) {
        AVCodecParameters *a_par = fmt_ctx->streams[a_idx]->codecpar;
        a_codec = avcodec_find_decoder(a_par->codec_id);
        if (!a_codec) {
            ret = -1;
            HubLog(HUB_LOG_ERROR, "audio decoder not found", true, db);
            HubLog(HUB_LOG_ERROR, "audio decoder not found", false, NULL);
            goto deinit_pxp;
        }

        a_ctx = avcodec_alloc_context3(a_codec);
        if (!a_ctx) {
            ret = -1;
            HubLog(HUB_LOG_ERROR, "alloc audio codec ctx failed", true, db);
            HubLog(HUB_LOG_ERROR, "alloc audio codec ctx failed", false, NULL);
            goto deinit_pxp;
        }

        ret = avcodec_parameters_to_context(a_ctx, a_par);
        if (ret < 0) {
            HubLog(HUB_LOG_ERROR, "audio parameters_to_context failed", true, db);
            HubLog(HUB_LOG_ERROR, "audio parameters_to_context failed", false, NULL);
            goto deinit_adec;
        }

        ret = avcodec_open2(a_ctx, a_codec, NULL);
        if (ret < 0) {
            HubLog(HUB_LOG_ERROR, "avcodec_open2(audio) failed", true, db);
            HubLog(HUB_LOG_ERROR, "avcodec_open2(audio) failed", false, NULL);
            goto deinit_adec;
        }

        AVChannelLayout out_ch, in_ch;
        av_channel_layout_default(&out_ch, VIDEO_OUT_CHANNELS);
        if (a_ctx->ch_layout.nb_channels > 0 && a_ctx->ch_layout.order != AV_CHANNEL_ORDER_UNSPEC) {
            av_channel_layout_copy(&in_ch, &a_ctx->ch_layout);
        } else {
            int n = (a_par->ch_layout.nb_channels > 0) ? a_par->ch_layout.nb_channels : 2;
            av_channel_layout_default(&in_ch, n);
        }

        ret = swr_alloc_set_opts2(&swr_ctx,
                                  &out_ch, AV_SAMPLE_FMT_S16, VIDEO_OUT_SAMPLE_RATE,
                                  &in_ch, a_ctx->sample_fmt, a_ctx->sample_rate,
                                  0, NULL);
        av_channel_layout_uninit(&out_ch);
        av_channel_layout_uninit(&in_ch);
        if (ret < 0 || !swr_ctx || swr_init(swr_ctx) < 0) {
            ret = -1;
            HubLog(HUB_LOG_ERROR, "swr_alloc_set_opts2/init failed", true, db);
            HubLog(HUB_LOG_ERROR, "swr_alloc_set_opts2/init failed", false, NULL);
            goto deinit_swr;
        }

        if (ma_context_init(NULL, 0, NULL, &ma_ctx) != MA_SUCCESS) {
            ret = -1;
            HubLog(HUB_LOG_ERROR, "ma_context_init failed", true, db);
            HubLog(HUB_LOG_ERROR, "ma_context_init failed", false, NULL);
            goto deinit_swr;
        }
        ma_ctx_inited = true;

        snprintf(dev_id.alsa, sizeof(dev_id.alsa), "%s", ALSA_CARD_DEVICE);
        ma_cfg = ma_device_config_init(ma_device_type_playback);
        ma_cfg.playback.pDeviceID = &dev_id;
        ma_cfg.playback.format    = ma_format_s16;
        ma_cfg.playback.channels  = VIDEO_OUT_CHANNELS;
        ma_cfg.sampleRate         = VIDEO_OUT_SAMPLE_RATE;
        ma_cfg.dataCallback       = On_VideoPlayAudio;
        ma_cfg.pUserData          = &actx;

        if (ma_device_init(&ma_ctx, &ma_cfg, &ma_dev) != MA_SUCCESS) {
            ret = -1;
            HubLog(HUB_LOG_ERROR, "ma_device_init failed", true, db);
            HubLog(HUB_LOG_ERROR, "ma_device_init failed", false, NULL);
            goto deinit_ma;
        }
        ma_dev_inited = true;

        if (video_duration_sec >= 0) {
            ret = CJson_SocketSend(VIDEOD_VIDEO_OBJECT_NAME, VIDEOD_VIDEO_ACTION_GET_TIME, video_duration_sec+1, false, video_socket_fd, GUID_SOCKET_PATHNAME);
            if(ret < 0){
                HubLog(HUB_LOG_ERROR, "Failed to send to guid", true, db);
                HubLog(HUB_LOG_ERROR, "Failed to send to guid", false, db);
            }
        } else {
            HubLog(HUB_LOG_WARN, "video duration unavailable (stream or missing header)", false, NULL);
            goto deinit_ma;
        }

        if (ma_device_start(&ma_dev) != MA_SUCCESS) {
            ret = -1;
            HubLog(HUB_LOG_ERROR, "ma_device_start failed", true, db);
            HubLog(HUB_LOG_ERROR, "ma_device_start failed", false, NULL);
            goto deinit_ma;
        }
    }

    pkt = av_packet_alloc();
    v_frame = av_frame_alloc();
    a_frame = av_frame_alloc();
    if (!pkt || !v_frame || !a_frame) {
        ret = -1;
        HubLog(HUB_LOG_ERROR, "alloc pkt/frame failed", true, db);
        HubLog(HUB_LOG_ERROR, "alloc pkt/frame failed", false, NULL);
        goto deinit_pkt_frame;
    }

    char cover_path[CJSON_MEMBER_BUF_LEN] = {0};
    /* 若指定目录存在视频流，先截取一帧存为封面，再复位到 0 秒从头播放 */
    if (v_idx >= 0 && v_ctx && Build_VideoCoverPath(path_name, cover_path, sizeof(cover_path)) == 0 && access(cover_path, F_OK) != 0) {
        /* 可选：先跳到第 1 秒避开片头黑屏；若视频不足 1 秒会自动回退到开头 */
        av_seek_frame(fmt_ctx, -1, 1 * AV_TIME_BASE, AVSEEK_FLAG_BACKWARD);
        avcodec_flush_buffers(v_ctx);

        bool saved = false;
        while (av_read_frame(fmt_ctx, pkt) >= 0) {
            if (pkt->stream_index == v_idx) {
                if (avcodec_send_packet(v_ctx, pkt) == 0) {
                    if (avcodec_receive_frame(v_ctx, v_frame) == 0) {
                        Save_FrameAsJpeg(v_frame, cover_path);
                        av_frame_unref(v_frame);
                        saved = true;
                    }
                }
            }
            av_packet_unref(pkt);
            if (saved) break;
        }

        /* 无论提取成功与否，都把流和解码器复位回视频开头，保证后续从头正常播放 */
        av_seek_frame(fmt_ctx, -1, 0, AVSEEK_FLAG_BACKWARD);
        avcodec_flush_buffers(v_ctx);
        if (a_ctx) avcodec_flush_buffers(a_ctx);
    }

    atomic_store(&g_Video_Status, VIDEOD_PARAM_START);
    g_video_thread_quit = 0;

    bool demux_eof = false;
    bool v_done = (v_idx < 0);
    bool a_done = (a_idx < 0);
    int seconds;
    /* 6. 主播放循环：统一只看 !g_video_thread_quit，需要退出时置 g_video_thread_quit = 1 */
    while (!g_video_thread_quit) {
        if (v_done && a_done) {
            g_video_thread_quit = 1;
            break;
        }

        if (atomic_load(&g_Video_Status) == VIDEOD_PARAM_STOP) {
            g_video_thread_quit = 1;
            break;
        }

        seconds = atomic_load(&g_VideoPlay_SecondsChanged);
        if(seconds >= 0){
            atomic_store(&g_VideoPlay_SecondsChanged, -1);
            VideoPlay_SeekSec(seconds);
        }

        /* 处理外部发起的进度跳转请求（仅在播放线程内执行，避免与解封装/解码器竞争） */
        if (atomic_exchange(&g_Video_Seek_Pending, false)) {
            int64_t target_us = atomic_load(&g_Video_Seek_Target_Us);

            /* 1. 钳位到容器有效时长上限 */
            if (fmt_ctx->duration != AV_NOPTS_VALUE && fmt_ctx->duration > 0 &&
                target_us > fmt_ctx->duration) {
                target_us = fmt_ctx->duration;
            }

            /* 2. 向后搜索最近关键帧跳转（按 AV_TIME_BASE 微秒） */
            int seek_ret = av_seek_frame(fmt_ctx, -1, target_us, AVSEEK_FLAG_BACKWARD);
            if (seek_ret >= 0) {
                /* 3. 清空音视频解码器内部残留帧 */
                if (v_ctx) avcodec_flush_buffers(v_ctx);
                if (a_ctx) avcodec_flush_buffers(a_ctx);

                /* 4. 复位重采样器，丢弃内部缓存采样 */
                if (swr_ctx) {
                    swr_init(swr_ctx);
                }

                /* 5. 清空音频 RingBuffer，并将 played_bytes 对齐到目标时间点以同步主时钟 */
                pthread_mutex_lock(&actx.rb.mtx);
                rb_clear(&actx.rb);
                audio_eof = false;
                actx.played_bytes = (uint64_t)(((double)target_us / (double)AV_TIME_BASE) * (double)VIDEO_OUT_SAMPLE_RATE) * VIDEO_FRAME_BYTES;
                pthread_mutex_unlock(&actx.rb.mtx);

                /* 6. 重置解封装与音视频流结束标志，重新开始送包/解码 */
                demux_eof = false;
                v_done = (v_idx < 0);
                a_done = (a_idx < 0);
            } else {
                HubLog(HUB_LOG_WARN, "av_seek_frame failed", false, NULL);
            }
        }

        if (atomic_load(&g_Video_Status) == VIDEOD_PARAM_PAUSE) {
            usleep(10000);
            continue;
        }

        if (!demux_eof) {
            int r = av_read_frame(fmt_ctx, pkt);
            if (r == AVERROR_EOF) {
                demux_eof = true;
                if (v_ctx) avcodec_send_packet(v_ctx, NULL);
                if (a_ctx) avcodec_send_packet(a_ctx, NULL);
            } else if (r < 0) {
                HubLog(HUB_LOG_ERROR, "av_read_frame failed", true, db);
                g_video_thread_quit = 1;
                break;
            } else {
                if (pkt->stream_index == v_idx && v_ctx) {
                    avcodec_send_packet(v_ctx, pkt);
                } else if (pkt->stream_index == a_idx && a_ctx) {
                    avcodec_send_packet(a_ctx, pkt);
                }
                av_packet_unref(pkt);
            }
        }

        /* 6a. 音频解码 -> 重采样 -> 写入你的 RingBuffer_t */
        if (a_ctx && !a_done) {
            while (!g_video_thread_quit) {
                int r = avcodec_receive_frame(a_ctx, a_frame);
                if (r == AVERROR(EAGAIN)) {
                    break;
                }
                if (r == AVERROR_EOF || r < 0) {
                    pthread_mutex_lock(&actx.rb.mtx);
                    audio_eof = true;
                    pthread_mutex_unlock(&actx.rb.mtx);
                    a_done = true;
                    break;
                }

                int out_samples = swr_get_out_samples(swr_ctx, a_frame->nb_samples);
                if (out_samples < 0) out_samples = a_frame->nb_samples * 2 + 64;
                int need_bytes = out_samples * VIDEO_FRAME_BYTES;
                if (need_bytes > pcm_tmp_cap) {
                    uint8_t *nb = (uint8_t *)realloc(pcm_tmp, (size_t)need_bytes);
                    if (!nb) {
                        av_frame_unref(a_frame);
                        g_video_thread_quit = 1;
                        break;
                    }
                    pcm_tmp = nb;
                    pcm_tmp_cap = need_bytes;
                }

                uint8_t *out_p[1] = { pcm_tmp };
                int conv = swr_convert(swr_ctx, out_p, out_samples,
                                       (const uint8_t **)a_frame->extended_data, a_frame->nb_samples);
                if (conv > 0) {
                    size_t total = (size_t)conv * VIDEO_FRAME_BYTES;
                    size_t off = 0;
                    while (off < total && !g_video_thread_quit) {
                        pthread_mutex_lock(&actx.rb.mtx);
                        size_t free_b = actx.rb.cap - actx.rb.used;
                        size_t chunk = total - off;
                        if (chunk > actx.rb.cap) chunk = actx.rb.cap;
                        if (chunk > free_b) {
                            pthread_mutex_unlock(&actx.rb.mtx);
                            usleep(5000);
                            continue;
                        }
                        rb_write(&actx.rb, pcm_tmp + off, chunk);
                        pthread_mutex_unlock(&actx.rb.mtx);
                        off += chunk;
                    }
                }
                av_frame_unref(a_frame);
            }
        }

        /* 6b. 视频解码 -> 同步到音频主时钟 -> sws 转 RGB565 -> 双缓冲刷 LCD */
        if (v_ctx && !v_done) {
            while (!g_video_thread_quit) {
                int r = avcodec_receive_frame(v_ctx, v_frame);
                if (r == AVERROR(EAGAIN)) {
                    break;
                }
                if (r == AVERROR_EOF || r < 0) {
                    v_done = true;
                    break;
                }

                int64_t raw_pts = (v_frame->best_effort_timestamp != AV_NOPTS_VALUE)
                                      ? v_frame->best_effort_timestamp
                                      : v_frame->pts;
                double v_pts = (raw_pts != AV_NOPTS_VALUE)
                                   ? (raw_pts * av_q2d(fmt_ctx->streams[v_idx]->time_base))
                                   : 0.0;

                if (a_idx >= 0 && ma_dev_inited) {
                    pthread_mutex_lock(&actx.rb.mtx);
                    uint64_t played = actx.played_bytes;
                    size_t a_used = actx.rb.used;
                    pthread_mutex_unlock(&actx.rb.mtx);

                    if (!audio_eof || a_used > 0) {
                        double a_clk = (double)played / (double)(VIDEO_OUT_SAMPLE_RATE * VIDEO_FRAME_BYTES);
                        double diff = v_pts - a_clk;
                        if (diff > 0.005) {
                            useconds_t slp = (useconds_t)(diff * 1000000.0);
                            if (slp > 100000) slp = 100000;
                            usleep(slp);
                        } else if (diff < -0.050) {
                            av_frame_unref(v_frame);
                            continue;
                        }
                    }
                }

                /* 优先走 PxP 硬件转换；若不支持或转换失败，回退到原有 sws_scale */
                uint8_t *src_rgb = NULL;
                size_t src_linesize = (size_t)dst_w * 2;
                bool pxp_ok = false;
#if !VIDEO_FORCE_SOFTWARE_CONVERT
                if (pxp_inited) {
                    int fw = v_ctx->width;
                    int fh = v_ctx->height;
                    uint8_t *p = (uint8_t *)pxp_in_bufs[pxp_buf_idx];
                    unsigned int used_bytes = 0;

                    if (pxp_in_fourcc == v4l2_fourcc('Y', 'U', '1', '2')) {
                        for (int y = 0; y < fh; y++) {
                            memcpy(p, v_frame->data[0] + (size_t)y * v_frame->linesize[0], (size_t)fw);
                            p += fw;
                        }
                        for (int y = 0; y < fh / 2; y++) {
                            memcpy(p, v_frame->data[1] + (size_t)y * v_frame->linesize[1], (size_t)(fw / 2));
                            p += fw / 2;
                        }
                        for (int y = 0; y < fh / 2; y++) {
                            memcpy(p, v_frame->data[2] + (size_t)y * v_frame->linesize[2], (size_t)(fw / 2));
                            p += fw / 2;
                        }
                        used_bytes = (unsigned int)(fw * fh * 3 / 2);
                    } else if (pxp_in_fourcc == v4l2_fourcc('4', '2', '2', 'P')) {
                        for (int y = 0; y < fh; y++) {
                            memcpy(p, v_frame->data[0] + (size_t)y * v_frame->linesize[0], (size_t)fw);
                            p += fw;
                        }
                        for (int y = 0; y < fh; y++) {
                            memcpy(p, v_frame->data[1] + (size_t)y * v_frame->linesize[1], (size_t)(fw / 2));
                            p += fw / 2;
                        }
                        for (int y = 0; y < fh; y++) {
                            memcpy(p, v_frame->data[2] + (size_t)y * v_frame->linesize[2], (size_t)(fw / 2));
                            p += fw / 2;
                        }
                        used_bytes = (unsigned int)(fw * fh * 2);
                    } else if (pxp_in_fourcc == v4l2_fourcc('N', 'V', '1', '2') ||
                               pxp_in_fourcc == v4l2_fourcc('N', 'V', '2', '1')) {
                        for (int y = 0; y < fh; y++) {
                            memcpy(p, v_frame->data[0] + (size_t)y * v_frame->linesize[0], (size_t)fw);
                            p += fw;
                        }
                        for (int y = 0; y < fh / 2; y++) {
                            memcpy(p, v_frame->data[1] + (size_t)y * v_frame->linesize[1], (size_t)fw);
                            p += fw;
                        }
                        used_bytes = (unsigned int)(fw * fh * 3 / 2);
                    } else if (pxp_in_fourcc == v4l2_fourcc('N', 'V', '1', '6')) {
                        for (int y = 0; y < fh; y++) {
                            memcpy(p, v_frame->data[0] + (size_t)y * v_frame->linesize[0], (size_t)fw);
                            p += fw;
                        }
                        for (int y = 0; y < fh; y++) {
                            memcpy(p, v_frame->data[1] + (size_t)y * v_frame->linesize[1], (size_t)fw);
                            p += fw;
                        }
                        used_bytes = (unsigned int)(fw * fh * 2);
                    } else if (pxp_in_fourcc == v4l2_fourcc('X', 'R', '2', '4')) {
                        for (int y = 0; y < fh; y++) {
                            memcpy(p, v_frame->data[0] + (size_t)y * v_frame->linesize[0], (size_t)(fw * 4));
                            p += fw * 4;
                        }
                        used_bytes = (unsigned int)(fw * fh * 4);
                    } else if (pxp_in_fourcc == v4l2_fourcc('R', 'G', 'B', 'P') ||
                               pxp_in_fourcc == v4l2_fourcc('R', 'G', 'B', 'O') ||
                               pxp_in_fourcc == v4l2_fourcc('R', '4', '4', '4') ||
                               pxp_in_fourcc == v4l2_fourcc('U', 'Y', 'V', 'Y') ||
                               pxp_in_fourcc == v4l2_fourcc('Y', 'U', 'Y', 'V') ||
                               pxp_in_fourcc == v4l2_fourcc('Y', 'V', 'Y', 'U')) {
                        for (int y = 0; y < fh; y++) {
                            memcpy(p, v_frame->data[0] + (size_t)y * v_frame->linesize[0], (size_t)(fw * 2));
                            p += fw * 2;
                        }
                        used_bytes = (unsigned int)(fw * fh * 2);
                    } else if (pxp_in_fourcc == v4l2_fourcc('G', 'R', 'E', 'Y')) {
                        for (int y = 0; y < fh; y++) {
                            memcpy(p, v_frame->data[0] + (size_t)y * v_frame->linesize[0], (size_t)fw);
                            p += fw;
                        }
                        used_bytes = (unsigned int)(fw * fh);
                    }

                    if (used_bytes > 0 && used_bytes <= pxp_in_len[pxp_buf_idx] &&
                        PXP_StartConvert(pxp_fd, pxp_buf_idx, used_bytes, &pxp_in_vb, &pxp_out_vb) == 0) {
                        src_rgb = (uint8_t *)pxp_out_bufs[pxp_out_vb.index];
                        pxp_ok = true;
                        pxp_buf_idx = (pxp_buf_idx + 1) % pxp_in_cnt;
                        static bool is_first = false;
                        if(!is_first){
                            is_first = true;
                            HubLog(HUB_LOG_INFO, "PxP hardware convert\r\n", false, NULL);
                        }
                    }
                }
#endif
                if (!pxp_ok) {
                    uint8_t *dst_data[4] = { NULL };
                    int dst_linesize[4] = { 0 };
                    av_image_fill_arrays(dst_data, dst_linesize, rgb_buf, dst_fmt, dst_w, dst_h, 1);
                    sws_scale(sws_ctx,
                              (const uint8_t *const *)v_frame->data, v_frame->linesize,
                              0, v_ctx->height,
                              dst_data, dst_linesize);
                    src_rgb = dst_data[0];
                    src_linesize = (size_t)dst_linesize[0];
                    static bool is_first = false;
                    if(!is_first){
                        is_first = true;
                        HubLog(HUB_LOG_INFO, "Software convert\r\n", false, NULL);
                    }
                }

                if (fb_base) {
                    unsigned char *dst_fb = fb_base + (size_t)fb_buf_index * screen_size;
                    uint32_t bpp_bytes = (var.bits_per_pixel > 0) ? (var.bits_per_pixel / 8) : 2;

                    /* [MODIFIED] 计算目标窗口单行可清零字节数（限制在 fix.line_length 内） */
                    size_t clear_w_bytes = (size_t)win_w * bpp_bytes;
                    if ((size_t)win_x * bpp_bytes < fix.line_length) {
                        size_t max_win_bytes = fix.line_length - (size_t)win_x * bpp_bytes;
                        if (clear_w_bytes > max_win_bytes) {
                            clear_w_bytes = max_win_bytes;
                        }
                    } else {
                        clear_w_bytes = 0;
                    }

                    // /* [MODIFIED] 首次刷屏或画面未填满窗口时，仅清零 [win_x, win_y, win_w, win_h] 窗口区域 */
                    // if ((!fb_cleared[fb_buf_index] || dst_w < win_w || dst_h < win_h) && clear_w_bytes > 0) {
                    //     for (int wy = 0; wy < win_h; wy++) {
                    //         int fb_y = win_y + wy;
                    //         if (fb_y < 0 || (uint32_t)fb_y >= var.yres) {
                    //             break;
                    //         }
                    //         unsigned char *win_row = dst_fb + (size_t)fb_y * fix.line_length +
                    //                                  (size_t)win_x * bpp_bytes;
                    //         memset(win_row, 0, clear_w_bytes);
                    //     }
                    //     fb_cleared[fb_buf_index] = true;
                    // }

                    /* [MODIFIED] 首次刷屏时直接清空整个屏幕（当前帧缓冲区域） */
                    if (!fb_cleared[fb_buf_index] && fix.line_length > 0 && var.yres > 0) {
                        memset(dst_fb, 0, (size_t)fix.line_length * var.yres);
                        fb_cleared[fb_buf_index] = true;
                    }

                    /* [MODIFIED] 居中坐标改为基于目标窗口 (win_x, win_y) 与窗口宽高 (win_w, win_h) */
                    int offset_x = win_x + ((win_w > dst_w) ? ((win_w - dst_w) / 2) : 0);
                    int offset_y = win_y + ((win_h > dst_h) ? ((win_h - dst_h) / 2) : 0);

                    /* 每行可拷贝的最大字节数（受限于行宽与右边界） */
                    size_t copy_w = (size_t)dst_w * bpp_bytes;
                    if (src_linesize < copy_w) {
                        copy_w = src_linesize;
                    }
                    if ((size_t)offset_x * bpp_bytes < fix.line_length) {
                        size_t max_from_x = fix.line_length - (size_t)offset_x * bpp_bytes;
                        if (copy_w > max_from_x) {
                            copy_w = max_from_x;
                        }
                    } else {
                        copy_w = 0;
                    }
                    for (int y = 0; y < dst_h; y++) {
                        int fb_y = offset_y + y;
                        if (fb_y < 0 || (uint32_t)fb_y >= var.yres) {
                            break;
                        }
                        unsigned char *dst_row = dst_fb + (size_t)fb_y * fix.line_length + (size_t)offset_x * bpp_bytes;
                        const unsigned char *src_row = src_rgb + (size_t)y * src_linesize;
                        if (copy_w > 0) {
                            memcpy(dst_row, src_row, copy_w);
                        }
                    }
                    var.yoffset = fb_buf_index * var.yres;
                    ioctl(lcd_fd, FBIOPAN_DISPLAY, &var);
                    ioctl(lcd_fd, FBIO_WAITFORVSYNC, &ret);
                    fb_buf_index = !fb_buf_index;
#if FPS_DEBUG
                    static uint32_t fps_frames = 0;
                    static struct timespec fps_last_ts = { 0, 0 };
                    fps_frames++;
                    struct timespec fps_now;
                    clock_gettime(CLOCK_MONOTONIC, &fps_now);
                    int64_t elapsed_ns = (int64_t)(fps_now.tv_sec - fps_last_ts.tv_sec) * 1000000000LL +
                                         (int64_t)(fps_now.tv_nsec - fps_last_ts.tv_nsec);
                    if (elapsed_ns >= 1000000000LL) {
                        double fps = (double)fps_frames * 1000000000.0 / (double)elapsed_ns;
                        printf("[VideoPlay] FPS: %.2f\r\n", fps);
                        fps_frames = 0;
                        fps_last_ts = fps_now;
                    }
#endif
                }

                if (pxp_ok) {
                    PXP_RestoreBufs(pxp_fd, &pxp_in_vb, &pxp_out_vb);
                }

                av_frame_unref(v_frame);
            }
        }
    }

    /* 7. 正常播完且未被要求强退时，等音频环形缓冲里剩余数据播完 */
    if (a_idx >= 0 && ma_dev_inited && !g_video_thread_quit &&
        atomic_load(&g_Video_Status) != VIDEOD_PARAM_STOP) {
        while (!g_video_thread_quit) {
            pthread_mutex_lock(&actx.rb.mtx);
            size_t rem = actx.rb.used;
            pthread_mutex_unlock(&actx.rb.mtx);
            if (rem == 0) break;
            usleep(10000);
        }
        if (!g_video_thread_quit) {
            usleep(50000);
        }
    }

deinit_pkt_frame:
    if (v_frame) av_frame_free(&v_frame);
    if (a_frame) av_frame_free(&a_frame);
    if (pkt)     av_packet_free(&pkt);
    free(pcm_tmp);
deinit_ma:
    if (ma_dev_inited) ma_device_uninit(&ma_dev);
    if (ma_ctx_inited) ma_context_uninit(&ma_ctx);
deinit_swr:
    if (swr_ctx) swr_free(&swr_ctx);
deinit_adec:
    if (a_ctx) avcodec_free_context(&a_ctx);
deinit_pxp:
    if (pxp_inited) {
        PXP_DeInit(&pxp_fd, pxp_in_bufs, pxp_in_len, pxp_in_cnt,
                   pxp_out_bufs, pxp_out_len, pxp_out_cnt);
    }
deinit_rgb:
    av_free(rgb_buf);
deinit_sws:
    if (sws_ctx) sws_freeContext(sws_ctx);
deinit_vdec:
    if (v_ctx) avcodec_free_context(&v_ctx);
deinit_fmt:
    if (fmt_ctx) avformat_close_input(&fmt_ctx);
deinit_lcd:
    if (fb_base && fb_base != MAP_FAILED) munmap(fb_base, fix.smem_len);
    if (lcd_fd >= 0) close(lcd_fd);
deinit_rb:
    rb_deinit(&actx.rb);
deinit_mutex:
    pthread_mutex_destroy(&actx.rb.mtx);

    atomic_store(&g_Video_Status, VIDEOD_PARAM_STOP);
    g_video_thread_quit = 1;
    HubLog(HUB_LOG_WARN, "videod video play thread exit", false, NULL);
    HubLog(HUB_LOG_WARN, "videod video play thread exit", true, db);

    if(ret < 0){
        int ret_tmp = CJson_SocketSend(VIDEOD_VIDEO_OBJECT_NAME, VIDEOD_VIDEO_ACTION_GET_TIME, -1, false, video_socket_fd, GUID_SOCKET_PATHNAME);
        if(ret_tmp < 0){
            HubLog(HUB_LOG_ERROR, "Failed to send to guid", true, db);
            HubLog(HUB_LOG_ERROR, "Failed to send to guid", false, db);
        }
    }
    return (void *)(intptr_t)ret;
}

/* 将任意常见 PCM 格式从交错 S16 缓冲转换并填入已分配的 a_frame（采样数为 a_frame_samples） */
static int Fill_AudioFrame_From_S16(AVFrame *a_frame,
                                   const AVCodecContext *a_enc_ctx,
                                   const uint8_t *src_s16,
                                   int nb_samples,
                                   int ch) {
    if (!a_frame || !a_enc_ctx || !src_s16 || nb_samples <= 0 || ch <= 0) {
        return -1;
    }

    const int16_t *in = (const int16_t *)src_s16;

    switch (a_enc_ctx->sample_fmt) {
        case AV_SAMPLE_FMT_S16: {
            /* 打包 S16：直接按交错字节数拷贝 */
            memcpy(a_frame->data[0], src_s16, (size_t)nb_samples * (size_t)ch * sizeof(int16_t));
            return 0;
        }
        case AV_SAMPLE_FMT_S16P: {
            /* 平面 S16P：每个声道独立一条 plane */
            for (int c = 0; c < ch; c++) {
                int16_t *dst_c = (int16_t *)a_frame->data[c];
                if (!dst_c) return -1;
                for (int s = 0; s < nb_samples; s++) {
                    dst_c[s] = in[s * ch + c];
                }
            }
            return 0;
        }
        case AV_SAMPLE_FMT_FLT: {
            /* 打包 FLT：[-32768, 32767] 归一化到 [-1.0, 1.0] */
            float *dst = (float *)a_frame->data[0];
            if (!dst) return -1;
            int total = nb_samples * ch;
            for (int i = 0; i < total; i++) {
                dst[i] = (float)in[i] / 32768.0f;
            }
            return 0;
        }
        case AV_SAMPLE_FMT_FLTP: {
            /* 平面 FLTP：每个声道独立一条 float plane */
            for (int c = 0; c < ch; c++) {
                float *dst_c = (float *)a_frame->data[c];
                if (!dst_c) return -1;
                for (int s = 0; s < nb_samples; s++) {
                    dst_c[s] = (float)in[s * ch + c] / 32768.0f;
                }
            }
            return 0;
        }
        case AV_SAMPLE_FMT_S32: {
            /* 打包 S32：左移 16 位对齐 32-bit 有符号整型 */
            int32_t *dst = (int32_t *)a_frame->data[0];
            if (!dst) return -1;
            int total = nb_samples * ch;
            for (int i = 0; i < total; i++) {
                dst[i] = ((int32_t)in[i]) << 16;
            }
            return 0;
        }
        case AV_SAMPLE_FMT_S32P: {
            /* 平面 S32P：每个声道独立一条 int32_t plane */
            for (int c = 0; c < ch; c++) {
                int32_t *dst_c = (int32_t *)a_frame->data[c];
                if (!dst_c) return -1;
                for (int s = 0; s < nb_samples; s++) {
                    dst_c[s] = ((int32_t)in[s * ch + c]) << 16;
                }
            }
            return 0;
        }
        default:
            return -1;
    }
}

static int V4L2_GetRealFps(int fd, int v4l2_type, int *out_num, int *out_den) {
    struct v4l2_streamparm parm;
    memset(&parm, 0, sizeof(parm));
    parm.type = (uint32_t)v4l2_type;

    if (ioctl(fd, VIDIOC_G_PARM, &parm) < 0) {
        return -1;
    }
    if (!(parm.parm.capture.capability & V4L2_CAP_TIMEPERFRAME)) {
        return -1;
    }

    uint32_t num = parm.parm.capture.timeperframe.numerator;
    uint32_t den = parm.parm.capture.timeperframe.denominator;
    if (num == 0 || den == 0) {
        return -1;
    }

    /* 常见帧率一般不超过 240fps，过滤异常驱动值 */
    if (den / num == 0 || den / num > 240) {
        return -1;
    }

    if (out_num) *out_num = (int)num;
    if (out_den) *out_den = (int)den;
    return 0;
}

/* miniaudio 音频采集回调：将麦克风输入的 PCM 写入你的 RingBuffer_t */
static void On_VideoRecAudio(ma_device *pDevice, void *pOutput, const void *pInput, ma_uint32 frameCount) {
    (void)pOutput;
    VRec_AudioCtx_t *actx = (VRec_AudioCtx_t *)pDevice->pUserData;
    if (!actx || !pInput || frameCount == 0) {
        return;
    }

    int st = atomic_load(&g_VideoRec_Status);
    if (g_videorec_thread_quit || st == VIDEOD_PARAM_PAUSE || st == VIDEOD_PARAM_STOP) {
        return;
    }

    size_t total_bytes = (size_t)frameCount * VIDIO_RECORD_FRAME_BYTES;

    pthread_mutex_lock(&actx->rb.mtx);
    size_t free_b = actx->rb.cap - actx->rb.used;
    size_t to_write = (total_bytes <= free_b) ? total_bytes : free_b;
    if (to_write > 0) {
        rb_write(&actx->rb, (const uint8_t *)pInput, to_write);
        actx->captured_bytes += to_write;
    }
    pthread_mutex_unlock(&actx->rb.mtx);
}

int Get_Backlogged_Buffer_Count(int fd, enum v4l2_buf_type buf_type, int buf_count) {
    int backlogged = 0;
    struct v4l2_buffer buf;

    for (int i = 0; i < buf_count; i++) {
        memset(&buf, 0, sizeof(buf));
        buf.type = buf_type;
        buf.memory = V4L2_MEMORY_MMAP; // 与你代码保持一致
        buf.index = i;

        if (ioctl(fd, VIDIOC_QUERYBUF, &buf) < 0) {
            perror("VIDIOC_QUERYBUF failed");
            return -1;
        }

        // 核心判断：DONE 标志置位，说明该 buffer 数据已就绪，但尚未被用户取走
        if (buf.flags & V4L2_BUF_FLAG_DONE) {
            backlogged++;
        }
    }
    return backlogged;
}

/* YUYV422 -> YUV420P 快速转换，A7 上 640x480 约 10ms */
static void yuyv422_to_yuv420p(const uint8_t *src,
                               uint8_t *dst_y, uint8_t *dst_u, uint8_t *dst_v,
                               int width, int height,
                               int y_linesize, int u_linesize, int v_linesize) {
    const int h2 = height / 2;
    const int w2 = width / 2;

    for (int row = 0; row < h2; row++) {
        const uint8_t *src0 = src + (size_t)(row * 2)     * width * 2;
        const uint8_t *src1 = src + (size_t)(row * 2 + 1) * width * 2;
        uint8_t *dy0 = dst_y + (size_t)(row * 2)     * y_linesize;
        uint8_t *dy1 = dst_y + (size_t)(row * 2 + 1) * y_linesize;
        uint8_t *du  = dst_u + (size_t)row * u_linesize;
        uint8_t *dv  = dst_v + (size_t)row * v_linesize;

        for (int x = 0; x < w2; x++) {
            /* YUYV 4 字节 = Y0 U0 Y1 V0 */
            dy0[x * 2 + 0] = src0[x * 4 + 0];   /* Y0 */
            dy0[x * 2 + 1] = src0[x * 4 + 2];   /* Y1 */
            dy1[x * 2 + 0] = src1[x * 4 + 0];   /* 下排 Y2 */
            dy1[x * 2 + 1] = src1[x * 4 + 2];   /* 下排 Y3 */
            du[x] = src0[x * 4 + 1];            /* 取上排 U（也可上下平均） */
            dv[x] = src0[x * 4 + 3];            /* 取上排 V */
        }
    }
}

/* 录制音视频线程：V4L2(640x480 YUYV) + miniaudio 采集 -> 优先 PxP 转格式/sws 兜底 -> FFmpeg 编码封装 */
void *VideoRecord_Thread(void *arg) {
    char *path_name = (char *)arg;
    int ret = 0;

    /* V4L2 采集 */
    int camera_fd = -1;
    int epoll_fd = -1;
    struct epoll_event event = {0};
    struct epoll_event events[1];
    int nfds = 0;
    struct v4l2_requestbuffers rb = {0};
    struct v4l2_buffer buf = {0};
    void *bufs[CAMERA_BUFFER_NUM] = {0};
    unsigned int bufs_length[CAMERA_BUFFER_NUM] = {0};
    int v4l2_type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    bool stream_on = false;

    /* 320x240：A7 单核算力妥协，640x480 在 90% CPU 下跑不动 */
    const unsigned int rec_w = VIDIO_RECORD_WIDTH;
    const unsigned int rec_h = VIDIO_RECORD_HEIGHT;
    const unsigned int rec_v4l2_fmt = V4L2_PIX_FMT_YUYV;
    const enum AVPixelFormat src_av_fmt = AV_PIX_FMT_YUYV422;

    /* PxP */
    int pxp_fd = -1;
    PicFmt_t pxp_src_fmt = {0}, pxp_dest_fmt = {0};
    void *pxp_in_bufs[PXP_BUFFER_NUM] = {0};
    void *pxp_out_bufs[PXP_BUFFER_NUM] = {0};
    unsigned int pxp_in_len[PXP_BUFFER_NUM] = {0};
    unsigned int pxp_out_len[PXP_BUFFER_NUM] = {0};
    unsigned int pxp_in_cnt = PXP_BUFFER_NUM;
    unsigned int pxp_out_cnt = PXP_BUFFER_NUM;
    struct v4l2_buffer pxp_in_vb = {0}, pxp_out_vb = {0};
    unsigned int pxp_buf_idx = 0;
    unsigned int pxp_in_bytes = rec_w * rec_h * 2;
    bool pxp_inited = false;

    /* 音频 */
    VRec_AudioCtx_t actx;
    memset(&actx, 0, sizeof(actx));
    pthread_mutex_init(&actx.rb.mtx, NULL);

    ma_context ma_ctx;
    ma_device_id cap_dev_id = {0};
    ma_device_config ma_cfg;
    ma_device ma_dev;
    bool ma_ctx_inited = false;
    bool ma_dev_inited = false;
    uint8_t *aud_tmp_buf = NULL;
    size_t aud_tmp_cap = 0;

    /* FFmpeg */
    AVFormatContext *ofmt_ctx = NULL;
    AVStream *v_st = NULL;
    AVStream *a_st = NULL;

    const AVCodec *v_codec = NULL;
    AVCodecContext *v_enc_ctx = NULL;
    struct SwsContext *sws_ctx = NULL;
    AVFrame *v_frame = NULL;
    AVPacket *v_pkt = NULL;
    bool need_pix_convert = false;

    const AVCodec *a_codec = NULL;
    AVCodecContext *a_enc_ctx = NULL;
    AVFrame *a_frame = NULL;
    AVPacket *a_pkt = NULL;
    int a_frame_samples = 0;
    size_t a_rb_read_bytes = 0;
    int a_enc_bps = 0;
    int64_t a_pts_samples = 0;

    bool header_written = false;
    int64_t v_start_us      = 0;   /* 录制起点（STREAMON 时刻） */
    int64_t v_paused_us     = 0;   /* 累计暂停时长 */
    int64_t v_pause_begin_us = 0;  /* 本次暂停起点，0 表示当前未暂停 */

    if (!path_name || path_name[0] == '\0') {
        ret = -1;
        HubLog(HUB_LOG_ERROR, "video record path_name invalid", true, db);
        HubLog(HUB_LOG_ERROR, "video record path_name invalid", false, NULL);
        goto deinit_mutex;
    }

    /* 1. 音频环形缓冲 */
    if (rb_init(&actx.rb, (size_t)VIDIO_RECORD_SAMPLE_RATE * VIDIO_RECORD_FRAME_BYTES) < 0) {
        ret = -1;
        HubLog(HUB_LOG_ERROR, "video record rb_init failed", true, db);
        HubLog(HUB_LOG_ERROR, "video record rb_init failed", false, NULL);
        goto deinit_mutex;
    }

    /* 2. 摄像头初始化 */
    ret = CameraInit(&camera_fd, &rb, bufs, bufs_length, rec_w, rec_h, rec_v4l2_fmt);
    if (ret < 0) {
        HubLog(HUB_LOG_ERROR, "video record camera init failed", true, db);
        HubLog(HUB_LOG_ERROR, "video record camera init failed", false, NULL);
        goto deinit_rb;
    }
    printf("g_VideoRec_Status: %d, g_videorec_thread_quit: %d\r\n", g_VideoRec_Status, g_videorec_thread_quit);
    /* ================================================================
     * 丢旧保新的前提：非阻塞 fd
     * 如果 CameraInit 里 open 已经带了 O_NONBLOCK，这两行是幂等的
     * ================================================================ */
    {
        int cam_flags = fcntl(camera_fd, F_GETFL, 0);
        if (cam_flags >= 0) fcntl(camera_fd, F_SETFL, cam_flags | O_NONBLOCK);
    }

    epoll_fd = epoll_create1(0);
    if (epoll_fd < 0) {
        perror("epoll_create1");
        ret = epoll_fd;
        HubLog(HUB_LOG_ERROR, "video record epoll_create1 failed", true, db);
        HubLog(HUB_LOG_ERROR, "video record epoll_create1 failed", false, NULL);
        goto deinit_cam;
    }

    event.events = EPOLLIN;
    event.data.fd = camera_fd;
    ret = epoll_ctl(epoll_fd, EPOLL_CTL_ADD, camera_fd, &event);
    if (ret < 0) {
        perror("epoll_ctl");
        HubLog(HUB_LOG_ERROR, "video record epoll_ctl failed", true, db);
        HubLog(HUB_LOG_ERROR, "video record epoll_ctl failed", false, NULL);
        goto deinit_epoll;
    }

    /* 3. 封装上下文 */
    ret = avformat_alloc_output_context2(&ofmt_ctx, NULL, NULL, path_name);
    if (ret < 0 || !ofmt_ctx) {
        ret = (ret < 0) ? ret : -1;
        HubLog(HUB_LOG_ERROR, "avformat_alloc_output_context2 failed", true, db);
        HubLog(HUB_LOG_ERROR, "avformat_alloc_output_context2 failed", false, NULL);
        goto deinit_epoll;
    }

    /* 4. 视频编码器：mpeg4 优先 */
    v_codec = avcodec_find_encoder(AV_CODEC_ID_MPEG4);
    if (!v_codec) v_codec = avcodec_find_encoder(AV_CODEC_ID_H263);
    if (!v_codec) v_codec = avcodec_find_encoder_by_name("libx264");
    if (!v_codec) {
        ret = -1;
        HubLog(HUB_LOG_ERROR, "video encoder not found", true, db);
        HubLog(HUB_LOG_ERROR, "video encoder not found", false, NULL);
        goto deinit_ofmt;
    }

    v_st = avformat_new_stream(ofmt_ctx, NULL);
    if (!v_st) {
        ret = -1;
        HubLog(HUB_LOG_ERROR, "avformat_new_stream(video) failed", true, db);
        HubLog(HUB_LOG_ERROR, "avformat_new_stream(video) failed", false, NULL);
        goto deinit_ofmt;
    }

    v_enc_ctx = avcodec_alloc_context3(v_codec);
    if (!v_enc_ctx) {
        ret = -1;
        HubLog(HUB_LOG_ERROR, "avcodec_alloc_context3(video) failed", true, db);
        HubLog(HUB_LOG_ERROR, "avcodec_alloc_context3(video) failed", false, NULL);
        goto deinit_ofmt;
    }

    int fps_num = VIDIO_RECORD_DEFAULT_FPS_TIMEBASE_NUM;
    int fps_den = VIDIO_RECORD_DEFAULT_FPS_TIMEBASE_DEN;
    int approx_fps = VIDIO_RECORD_DEFAULT_FPS_TIMEBASE_DEN / VIDIO_RECORD_DEFAULT_FPS_TIMEBASE_NUM;
    if (V4L2_GetRealFps(camera_fd, v4l2_type, &fps_num, &fps_den) == 0) {
        approx_fps = (int)((double)fps_den / (double)fps_num + 0.5);
        if (approx_fps <= 0)
            approx_fps = VIDIO_RECORD_DEFAULT_FPS_TIMEBASE_DEN / VIDIO_RECORD_DEFAULT_FPS_TIMEBASE_NUM;
    }

    /* 毫秒时基，配合 wallclock PTS */
    v_enc_ctx->time_base = (AVRational){1, 1000};
    v_enc_ctx->framerate = (AVRational){approx_fps, 1};
    v_enc_ctx->width  = (int)rec_w;
    v_enc_ctx->height = (int)rec_h;
    v_enc_ctx->max_b_frames = 0;
    v_enc_ctx->pix_fmt = AV_PIX_FMT_YUV420P;
    v_enc_ctx->thread_count = 1;
    v_enc_ctx->bit_rate = 500000;
    v_enc_ctx->bit_rate_tolerance = 500000;
    v_enc_ctx->gop_size = approx_fps;

    if (v_codec->pix_fmts) {
        bool yuyv_ok = false;
        for (int i = 0; v_codec->pix_fmts[i] != AV_PIX_FMT_NONE; i++) {
            if (v_codec->pix_fmts[i] == AV_PIX_FMT_YUYV422) { yuyv_ok = true; break; }
        }
        if (yuyv_ok) v_enc_ctx->pix_fmt = AV_PIX_FMT_YUYV422;
    }
    need_pix_convert = (v_enc_ctx->pix_fmt != src_av_fmt);

    if (v_codec->id == AV_CODEC_ID_MPEG4) {
        av_opt_set_int(v_enc_ctx->priv_data, "qmin", 20, 0);
        av_opt_set_int(v_enc_ctx->priv_data, "qmax", 20, 0);
        av_opt_set_int(v_enc_ctx->priv_data, "qscale", 20, 0);
        av_opt_set(v_enc_ctx->priv_data, "me_method", "epzs", 0);
        av_opt_set_int(v_enc_ctx->priv_data, "me_range", 16, 0);
    } else if (v_codec->id == AV_CODEC_ID_H264) {
        av_opt_set(v_enc_ctx->priv_data, "preset", "ultrafast", 0);
        av_opt_set(v_enc_ctx->priv_data, "tune", "zerolatency", 0);
    }

    if (ofmt_ctx->oformat->flags & AVFMT_GLOBALHEADER)
        v_enc_ctx->flags |= AV_CODEC_FLAG_GLOBAL_HEADER;

    ret = avcodec_open2(v_enc_ctx, v_codec, NULL);
    if (ret < 0) {
        HubLog(HUB_LOG_ERROR, "avcodec_open2(video) failed", true, db);
        HubLog(HUB_LOG_ERROR, "avcodec_open2(video) failed", false, NULL);
        goto deinit_venc;
    }

    // printf("[VREC] video encoder = %s, pix_fmt = %d, time_base = %d/%d\n",
    //        v_codec->name, v_enc_ctx->pix_fmt,
    //        v_enc_ctx->time_base.num, v_enc_ctx->time_base.den);

    ret = avcodec_parameters_from_context(v_st->codecpar, v_enc_ctx);
    if (ret < 0) {
        HubLog(HUB_LOG_ERROR, "avcodec_parameters_from_context(video) failed", true, db);
        HubLog(HUB_LOG_ERROR, "avcodec_parameters_from_context(video) failed", false, NULL);
        goto deinit_venc;
    }
    v_st->time_base = v_enc_ctx->time_base;

    /* 5. 转换 */
    if (need_pix_convert) {
        sws_ctx = sws_getContext((int)rec_w, (int)rec_h, src_av_fmt,
                                 (int)rec_w, (int)rec_h, v_enc_ctx->pix_fmt,
                                 SWS_FAST_BILINEAR, NULL, NULL, NULL);
        if (!sws_ctx) {
            ret = -1;
            HubLog(HUB_LOG_ERROR, "video record sws_getContext failed", true, db);
            HubLog(HUB_LOG_ERROR, "video record sws_getContext failed", false, NULL);
            goto deinit_venc;
        }

        if (v_enc_ctx->pix_fmt == AV_PIX_FMT_YUV420P) {
            pxp_src_fmt.width = rec_w;
            pxp_src_fmt.height = rec_h;
            pxp_src_fmt.pixelformat = v4l2_fourcc('Y', 'U', 'Y', 'V');
            pxp_dest_fmt.width = rec_w;
            pxp_dest_fmt.height = rec_h;
            pxp_dest_fmt.pixelformat = v4l2_fourcc('N', 'V', '1', '2');

            if (PXP_Init(&pxp_fd, &pxp_src_fmt, &pxp_dest_fmt,
                         pxp_in_bufs, pxp_in_len, &pxp_in_cnt,
                         pxp_out_bufs, pxp_out_len, &pxp_out_cnt) == 0) {
                pxp_inited = true;
            } else {
                pxp_inited = false;
                HubLog(HUB_LOG_WARN, "video record PXP_Init failed, fallback to sws", true, db);
            }
        }
    }

    v_frame = av_frame_alloc();
    v_pkt = av_packet_alloc();
    if (!v_frame || !v_pkt) {
        ret = -1;
        HubLog(HUB_LOG_ERROR, "alloc video frame/pkt failed", true, db);
        HubLog(HUB_LOG_ERROR, "alloc video frame/pkt failed", false, NULL);
        goto deinit_vpf;
    }
    v_frame->format = v_enc_ctx->pix_fmt;
    v_frame->width  = (int)rec_w;
    v_frame->height = (int)rec_h;
    ret = av_frame_get_buffer(v_frame, 32);
    if (ret < 0) {
        HubLog(HUB_LOG_ERROR, "video av_frame_get_buffer failed", true, db);
        HubLog(HUB_LOG_ERROR, "video av_frame_get_buffer failed", false, NULL);
        goto deinit_vpf;
    }

    /* 6. 音频编码器 */
    a_codec = avcodec_find_encoder(AV_CODEC_ID_AAC);
    if (!a_codec) a_codec = avcodec_find_encoder(AV_CODEC_ID_MP2);
    if (!a_codec) {
        ret = -1;
        HubLog(HUB_LOG_ERROR, "audio encoder(aac/mp2) not found", true, db);
        HubLog(HUB_LOG_ERROR, "audio encoder(aac/mp2) not found", false, NULL);
        goto deinit_vpf;
    }

    a_st = avformat_new_stream(ofmt_ctx, NULL);
    if (!a_st) {
        ret = -1;
        HubLog(HUB_LOG_ERROR, "avformat_new_stream(audio) failed", true, db);
        HubLog(HUB_LOG_ERROR, "avformat_new_stream(audio) failed", false, NULL);
        goto deinit_vpf;
    }

    a_enc_ctx = avcodec_alloc_context3(a_codec);
    if (!a_enc_ctx) {
        ret = -1;
        HubLog(HUB_LOG_ERROR, "avcodec_alloc_context3(audio) failed", true, db);
        HubLog(HUB_LOG_ERROR, "avcodec_alloc_context3(audio) failed", false, NULL);
        goto deinit_vpf;
    }

    av_channel_layout_default(&a_enc_ctx->ch_layout, VIDIO_RECORD_CHANNELS);
    a_enc_ctx->sample_rate = VIDIO_RECORD_SAMPLE_RATE;
    a_enc_ctx->sample_fmt  = AV_SAMPLE_FMT_S16;
    a_enc_ctx->bit_rate    = 64000;
    a_enc_ctx->time_base   = (AVRational){1, VIDIO_RECORD_SAMPLE_RATE};

    if (a_codec->sample_fmts) {
        bool s16_ok = false;
        for (int i = 0; a_codec->sample_fmts[i] != AV_SAMPLE_FMT_NONE; i++) {
            if (a_codec->sample_fmts[i] == AV_SAMPLE_FMT_S16) { s16_ok = true; break; }
        }
        if (!s16_ok && a_codec->sample_fmts[0] != AV_SAMPLE_FMT_NONE)
            a_enc_ctx->sample_fmt = a_codec->sample_fmts[0];
    }

    a_enc_bps = av_get_bytes_per_sample(a_enc_ctx->sample_fmt);
    if (a_enc_bps <= 0) {
        ret = -1;
        HubLog(HUB_LOG_ERROR, "unsupported audio encoder sample_fmt", true, db);
        HubLog(HUB_LOG_ERROR, "unsupported audio encoder sample_fmt", false, NULL);
        goto deinit_aenc;
    }

    if (ofmt_ctx->oformat->flags & AVFMT_GLOBALHEADER)
        a_enc_ctx->flags |= AV_CODEC_FLAG_GLOBAL_HEADER;

    ret = avcodec_open2(a_enc_ctx, a_codec, NULL);
    if (ret < 0) {
        HubLog(HUB_LOG_ERROR, "avcodec_open2(audio) failed", true, db);
        HubLog(HUB_LOG_ERROR, "avcodec_open2(audio) failed", false, NULL);
        goto deinit_aenc;
    }

    ret = avcodec_parameters_from_context(a_st->codecpar, a_enc_ctx);
    if (ret < 0) {
        HubLog(HUB_LOG_ERROR, "avcodec_parameters_from_context(audio) failed", true, db);
        HubLog(HUB_LOG_ERROR, "avcodec_parameters_from_context(audio) failed", false, NULL);
        goto deinit_aenc;
    }
    a_st->time_base = a_enc_ctx->time_base;

    a_frame_samples = (a_enc_ctx->frame_size > 0) ? a_enc_ctx->frame_size : 1024;
    a_rb_read_bytes = (size_t)a_frame_samples * VIDIO_RECORD_FRAME_BYTES;

    a_frame = av_frame_alloc();
    a_pkt = av_packet_alloc();
    if (!a_frame || !a_pkt) {
        ret = -1;
        HubLog(HUB_LOG_ERROR, "alloc audio frame/pkt failed", true, db);
        HubLog(HUB_LOG_ERROR, "alloc audio frame/pkt failed", false, NULL);
        goto deinit_apf;
    }
    a_frame->nb_samples = a_frame_samples;
    a_frame->format = a_enc_ctx->sample_fmt;
    av_channel_layout_copy(&a_frame->ch_layout, &a_enc_ctx->ch_layout);
    ret = av_frame_get_buffer(a_frame, 0);
    if (ret < 0) {
        HubLog(HUB_LOG_ERROR, "audio av_frame_get_buffer failed", true, db);
        HubLog(HUB_LOG_ERROR, "audio av_frame_get_buffer failed", false, NULL);
        goto deinit_apf;
    }

    aud_tmp_cap = a_rb_read_bytes;
    aud_tmp_buf = (uint8_t *)malloc(aud_tmp_cap);
    if (!aud_tmp_buf) {
        ret = -1;
        HubLog(HUB_LOG_ERROR, "alloc aud_tmp_buf failed", true, db);
        HubLog(HUB_LOG_ERROR, "alloc aud_tmp_buf failed", false, NULL);
        goto deinit_apf;
    }

    /* 7. miniaudio */
    if (ma_context_init(NULL, 0, NULL, &ma_ctx) != MA_SUCCESS) {
        ret = -1;
        HubLog(HUB_LOG_ERROR, "video record ma_context_init failed", true, db);
        HubLog(HUB_LOG_ERROR, "video record ma_context_init failed", false, NULL);
        goto deinit_ma;
    }
    ma_ctx_inited = true;

    snprintf(cap_dev_id.alsa, sizeof(cap_dev_id.alsa), "%s", ALSA_CARD_DEVICE);
    ma_cfg = ma_device_config_init(ma_device_type_capture);
    ma_cfg.capture.pDeviceID = &cap_dev_id;
    ma_cfg.capture.format    = ma_format_s16;
    ma_cfg.capture.channels  = VIDIO_RECORD_CHANNELS;
    ma_cfg.sampleRate        = VIDIO_RECORD_SAMPLE_RATE;
    ma_cfg.dataCallback      = On_VideoRecAudio;
    ma_cfg.pUserData         = &actx;

    if (ma_device_init(&ma_ctx, &ma_cfg, &ma_dev) != MA_SUCCESS) {
        ret = -1;
        HubLog(HUB_LOG_ERROR, "video record ma_device_init failed", true, db);
        HubLog(HUB_LOG_ERROR, "video record ma_device_init failed", false, NULL);
        goto deinit_ma;
    }
    ma_dev_inited = true;

    /* 8. 输出文件 + 启动 */
    if (!(ofmt_ctx->oformat->flags & AVFMT_NOFILE)) {
        ret = avio_open(&ofmt_ctx->pb, path_name, AVIO_FLAG_WRITE);
        if (ret < 0) {
            HubLog(HUB_LOG_ERROR, "avio_open output file failed", true, db);
            HubLog(HUB_LOG_ERROR, "avio_open output file failed", false, NULL);
            goto deinit_ma;
        }
    }

    ret = avformat_write_header(ofmt_ctx, NULL);
    if (ret < 0) {
        HubLog(HUB_LOG_ERROR, "avformat_write_header failed", true, db);
        HubLog(HUB_LOG_ERROR, "avformat_write_header failed", false, NULL);
        goto deinit_avio;
    }
    header_written = true;

    if (ma_device_start(&ma_dev) != MA_SUCCESS) {
        ret = -1;
        HubLog(HUB_LOG_ERROR, "video record ma_device_start failed", true, db);
        HubLog(HUB_LOG_ERROR, "video record ma_device_start failed", false, NULL);
        goto deinit_avio;
    }

    ret = ioctl(camera_fd, VIDIOC_STREAMON, &v4l2_type);
    if (ret < 0) {
        perror("VIDIOC_STREAMON");
        HubLog(HUB_LOG_ERROR, "video record streamon failed", true, db);
        HubLog(HUB_LOG_ERROR, "video record streamon failed", false, NULL);
        goto deinit_avio;
    }
    stream_on = true;

    /* ========== 新增：录制起点在 STREAMON 之后立刻记录 ========== */
    {
        struct timespec t;
        clock_gettime(CLOCK_MONOTONIC, &t);
        v_start_us = (int64_t)t.tv_sec * 1000000LL + t.tv_nsec / 1000;
    }

    HubLog(HUB_LOG_INFO, "video record started", false, NULL);

    /* 9. 主循环 */
    printf("g_VideoRec_Status: %d, g_videorec_thread_quit: %d\r\n", g_VideoRec_Status, g_videorec_thread_quit);
    while (!g_videorec_thread_quit) {
        if (atomic_load(&g_VideoRec_Status) == VIDEOD_PARAM_STOP) {
            g_videorec_thread_quit = 1;
            break;
        }
        if (atomic_load(&g_VideoRec_Status) == VIDEOD_PARAM_PAUSE) {
            if (v_pause_begin_us == 0) {
                struct timespec t;
                clock_gettime(CLOCK_MONOTONIC, &t);
                v_pause_begin_us = (int64_t)t.tv_sec * 1000000LL + t.tv_nsec / 1000;

                /* 清空音频 ring buffer：暂停瞬间残留的音频是"暂停前"的，
                * 恢复后如果先消费它们，音频内容会和视频时间轴错位。
                * 直接读掉丢弃即可。 */
                pthread_mutex_lock(&actx.rb.mtx);
                {
                    uint8_t skip[1024];
                    size_t used;
                    while ((used = actx.rb.used) > 0) {
                        size_t n = used > sizeof(skip) ? sizeof(skip) : used;
                        rb_read(&actx.rb, skip, n);
                    }
                }
                pthread_mutex_unlock(&actx.rb.mtx);
            }
            usleep(10000);
            continue;
        }

        if (v_pause_begin_us != 0) {
            struct timespec t;
            clock_gettime(CLOCK_MONOTONIC, &t);
            int64_t now_us = (int64_t)t.tv_sec * 1000000LL + t.tv_nsec / 1000;
            v_paused_us += now_us - v_pause_begin_us;
            v_pause_begin_us = 0;
        }

        /* ============================================================
         * 9a. 视频：DQBUF 循环取到最新帧，旧帧立即 QBUF 归还（丢弃）
         *
         * 处理慢于采集时，缓冲里会积压多帧 DONE 状态的 buffer。
         * 这里把它们全部 DQBUF 出来，只保留 sequence 最大的那个（最新），
         * 其余立即 QBUF 归还给驱动。结果：
         *   - 延迟不再累积，永远处理最新画面
         *   - 实际帧率 = 处理速度（不是驱动出帧速度）
         *   - 配合 wallclock PTS，视频时长仍然正确
         * ============================================================ */
        nfds = epoll_wait(epoll_fd, events, ARRAYSIZE(events), 20);
        if (nfds < 0 && errno != EINTR) {
            HubLog(HUB_LOG_ERROR, "video record epoll_wait failed", true, db);
            g_videorec_thread_quit = 1;
            break;
        }

        for (int i = 0; i < nfds && !g_videorec_thread_quit; i++) {
            if (!(events[i].events & EPOLLIN) || events[i].data.fd != camera_fd)
                continue;

            struct v4l2_buffer latest = {0};
            bool have_latest = false;

            /* 把当前所有已完成的 buffer 都取出来，只留最后一帧 */
            while (1) {
                struct v4l2_buffer tmp = {0};
                tmp.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
                tmp.memory = V4L2_MEMORY_MMAP;

                if (ioctl(camera_fd, VIDIOC_DQBUF, &tmp) < 0) {
                    if (errno == EAGAIN) break;       /* 没有更多，退出 */
                    if (errno == EINTR) continue;
                    perror("VIDIOC_DQBUF");
                    HubLog(HUB_LOG_ERROR, "video record dqbuf failed", true, db);
                    HubLog(HUB_LOG_ERROR, "video record dqbuf failed", false, NULL);
                    g_videorec_thread_quit = 1;
                    break;
                }

                /* 如果之前已经存了一帧，说明它是旧的，立即归还（丢弃） */
                if (have_latest) {
                    if (ioctl(camera_fd, VIDIOC_QBUF, &latest) < 0)
                        perror("VIDIOC_QBUF (drop)");
                }
                latest = tmp;
                have_latest = true;
            }

            if (g_videorec_thread_quit) break;
            if (!have_latest) continue;   /* 这次没取到帧，等下一次 epoll */

            /* 把最新帧赋给函数开头的 buf 变量，复用后续处理逻辑 */
            buf = latest;

            if (av_frame_make_writable(v_frame) >= 0) {
                bool frame_ready = false;

                if (!need_pix_convert) {
                    const uint8_t *src_p = (const uint8_t *)bufs[buf.index];
                    for (int y = 0; y < (int)rec_h; y++) {
                        memcpy(v_frame->data[0] + (size_t)y * v_frame->linesize[0],
                               src_p + (size_t)y * rec_w * 2,
                               rec_w * 2);
                    }
                    frame_ready = true;
                } else {
                    bool converted = false;
#if !VIDEO_RECORD_FORCE_SOFTWARE_CONVERT
                    if (pxp_inited && pxp_buf_idx < pxp_in_cnt && pxp_in_bufs[pxp_buf_idx]) {
                        unsigned int copy_b = (buf.bytesused > 0 && buf.bytesused <= pxp_in_bytes)
                                                  ? buf.bytesused : pxp_in_bytes;
                        if (copy_b <= pxp_in_len[pxp_buf_idx]) {
                            memcpy(pxp_in_bufs[pxp_buf_idx], bufs[buf.index], copy_b);
                            if (PXP_StartConvert(pxp_fd, pxp_buf_idx, copy_b,
                                                 &pxp_in_vb, &pxp_out_vb) == 0) {
                                uint8_t *nv12 = (uint8_t *)pxp_out_bufs[pxp_out_vb.index];
                                const uint8_t *src_y  = nv12;
                                const uint8_t *src_uv = nv12 + (size_t)rec_w * rec_h;

                                for (int y = 0; y < (int)rec_h; y++) {
                                    memcpy(v_frame->data[0] + (size_t)y * v_frame->linesize[0],
                                           src_y + (size_t)y * rec_w, rec_w);
                                }
                                for (int y = 0; y < (int)(rec_h / 2); y++) {
                                    const uint8_t *row_uv = src_uv + (size_t)y * rec_w;
                                    uint8_t *dst_u = v_frame->data[1] + (size_t)y * v_frame->linesize[1];
                                    uint8_t *dst_v = v_frame->data[2] + (size_t)y * v_frame->linesize[2];
                                    for (int x = 0; x < (int)(rec_w / 2); x++) {
                                        dst_u[x] = row_uv[x * 2 + 0];
                                        dst_v[x] = row_uv[x * 2 + 1];
                                    }
                                }
                                converted = true;
                            }
                            PXP_RestoreBufs(pxp_fd, &pxp_in_vb, &pxp_out_vb);
                            pxp_buf_idx = (pxp_buf_idx + 1) % pxp_in_cnt;
                        }
                    }
#endif
                    if (!converted && sws_ctx) {
                        const uint8_t *src_data[4] = { (const uint8_t *)bufs[buf.index], NULL, NULL, NULL };
                        int src_linesize[4] = { (int)(rec_w * 2), 0, 0, 0 };
                        int h_out = sws_scale(sws_ctx, src_data, src_linesize,
                                              0, (int)rec_h,
                                              v_frame->data, v_frame->linesize);
                        if (h_out > 0) converted = true;
                    }
                    frame_ready = converted;
                }

                if (frame_ready) {
                    /* ========== wallclock PTS = 当前时刻 - 起点 - 累计暂停 ==========
                    * 暂停期间 CLOCK_MONOTONIC 一直在走，如果不减去暂停时长，
                    * PTS 会包含暂停的时间，视频时长被拉长。
                    * 减去 v_paused_us 后，PTS 只反映"有效录制时间"。
                    */
                    struct timespec ts_now;
                    clock_gettime(CLOCK_MONOTONIC, &ts_now);
                    int64_t now_us = (int64_t)ts_now.tv_sec * 1000000LL + ts_now.tv_nsec / 1000;
                    int64_t effective_us = now_us - v_start_us - v_paused_us;
                    if (effective_us < 0) effective_us = 0;   /* 防御时钟异常回跳 */
                    v_frame->pts = av_rescale_q(effective_us,
                                                (AVRational){1, 1000000},
                                                v_enc_ctx->time_base);

                    if (avcodec_send_frame(v_enc_ctx, v_frame) >= 0) {
                        while (avcodec_receive_packet(v_enc_ctx, v_pkt) >= 0) {
                            av_packet_rescale_ts(v_pkt, v_enc_ctx->time_base, v_st->time_base);
                            v_pkt->stream_index = v_st->index;
                            av_interleaved_write_frame(ofmt_ctx, v_pkt);
                            av_packet_unref(v_pkt);
                        }
                    } else {
                        HubLog(HUB_LOG_ERROR, "video record send frame failed", true, db);
                        HubLog(HUB_LOG_ERROR, "video record send frame failed", false, NULL);
                    }
                }
            }

            /* 归还处理完的这一帧 */
            if (ioctl(camera_fd, VIDIOC_QBUF, &buf) < 0) {
                perror("VIDIOC_QBUF");
                HubLog(HUB_LOG_ERROR, "video record qbuf failed", true, db);
                HubLog(HUB_LOG_ERROR, "video record qbuf failed", false, NULL);
                g_videorec_thread_quit = 1;
                break;
            }
        }

        /* 9b. 音频：每轮最多消费 3 帧，避免抢主循环 */
        int max_a_per_round = 3;
        while (max_a_per_round-- > 0 && !g_videorec_thread_quit) {
            bool enough = false;
            pthread_mutex_lock(&actx.rb.mtx);
            enough = (actx.rb.used >= a_rb_read_bytes);
            pthread_mutex_unlock(&actx.rb.mtx);
            if (!enough) break;

            pthread_mutex_lock(&actx.rb.mtx);
            size_t got = rb_read(&actx.rb, aud_tmp_buf, a_rb_read_bytes);
            pthread_mutex_unlock(&actx.rb.mtx);
            if (got < a_rb_read_bytes) break;

            if (av_frame_make_writable(a_frame) >= 0) {
                if (Fill_AudioFrame_From_S16(a_frame, a_enc_ctx, aud_tmp_buf,
                                             a_frame_samples, VIDIO_RECORD_CHANNELS) == 0) {
                    a_frame->pts = a_pts_samples;
                    a_pts_samples += a_frame_samples;
                    if (avcodec_send_frame(a_enc_ctx, a_frame) >= 0) {
                        while (avcodec_receive_packet(a_enc_ctx, a_pkt) >= 0) {
                            av_packet_rescale_ts(a_pkt, a_enc_ctx->time_base, a_st->time_base);
                            a_pkt->stream_index = a_st->index;
                            av_interleaved_write_frame(ofmt_ctx, a_pkt);
                            av_packet_unref(a_pkt);
                        }
                    }
                }
            }
        }
    }

    /* 10. 冲刷 + trailer */
    if (v_enc_ctx && avcodec_send_frame(v_enc_ctx, NULL) >= 0) {
        while (avcodec_receive_packet(v_enc_ctx, v_pkt) >= 0) {
            av_packet_rescale_ts(v_pkt, v_enc_ctx->time_base, v_st->time_base);
            v_pkt->stream_index = v_st->index;
            av_interleaved_write_frame(ofmt_ctx, v_pkt);
            av_packet_unref(v_pkt);
        }
    }
    if (a_enc_ctx && avcodec_send_frame(a_enc_ctx, NULL) >= 0) {
        while (avcodec_receive_packet(a_enc_ctx, a_pkt) >= 0) {
            av_packet_rescale_ts(a_pkt, a_enc_ctx->time_base, a_st->time_base);
            a_pkt->stream_index = a_st->index;
            av_interleaved_write_frame(ofmt_ctx, a_pkt);
            av_packet_unref(a_pkt);
        }
    }
    if (header_written && ofmt_ctx)
        av_write_trailer(ofmt_ctx);
    ret = 0;

deinit_avio:
    if (ofmt_ctx && !(ofmt_ctx->oformat->flags & AVFMT_NOFILE) && ofmt_ctx->pb)
        avio_closep(&ofmt_ctx->pb);
deinit_ma:
    if (ma_dev_inited) ma_device_uninit(&ma_dev);
    if (ma_ctx_inited) ma_context_uninit(&ma_ctx);
    free(aud_tmp_buf);
deinit_apf:
    if (a_pkt) av_packet_free(&a_pkt);
    if (a_frame) av_frame_free(&a_frame);
deinit_aenc:
    if (a_enc_ctx) avcodec_free_context(&a_enc_ctx);
deinit_vpf:
    if (v_pkt) av_packet_free(&v_pkt);
    if (v_frame) av_frame_free(&v_frame);
    if (pxp_inited)
        PXP_DeInit(&pxp_fd, pxp_in_bufs, pxp_in_len, pxp_in_cnt,
                   pxp_out_bufs, pxp_out_len, pxp_out_cnt);
    if (sws_ctx) sws_freeContext(sws_ctx);
deinit_venc:
    if (v_enc_ctx) avcodec_free_context(&v_enc_ctx);
deinit_ofmt:
    if (ofmt_ctx) avformat_free_context(ofmt_ctx);
deinit_epoll:
    if (epoll_fd >= 0) close(epoll_fd);
deinit_cam:
    if (camera_fd >= 0) {
        if (stream_on) ioctl(camera_fd, VIDIOC_STREAMOFF, &v4l2_type);
        for (unsigned int i = 0; i < rb.count; i++) {
            if (bufs[i] && bufs[i] != MAP_FAILED)
                munmap(bufs[i], bufs_length[i]);
        }
        close(camera_fd);
    }
deinit_rb:
    rb_deinit(&actx.rb);
deinit_mutex:
    pthread_mutex_destroy(&actx.rb.mtx);

    atomic_store(&g_VideoRec_Status, VIDEOD_PARAM_STOP);
    g_videorec_thread_quit = 1;
    HubLog(HUB_LOG_WARN, "videod video record thread exit", false, NULL);
    HubLog(HUB_LOG_WARN, "videod video record thread exit", true, db);

    return (void *)(intptr_t)ret;
}

static void QuitSignal_Handler(int sig){
    g_video_thread_quit = 1;
    g_camera_thread_quit = 1;
    g_audio_thread_quit = 1;
    g_videorec_thread_quit = 1;
    g_quit = 1;
}

int main(void){
    int epoll_fd = epoll_create1(0);
    struct epoll_event event;
    struct epoll_event events[1];
    int nfds;
    int ret=0;
    struct sigaction sa = {0};
    char cjson_str[CJSON_BUF_LEN] = {0}, object_name[CJSON_MEMBER_BUF_LEN] = {0}, action_name[CJSON_MEMBER_BUF_LEN] = {0};
    int cjson_param = 0;
    bool cjson_is_ret;
    struct sockaddr_un socket_addr;
    struct timespec time_now, time_pre;
    socklen_t socket_addr_len;
    unsigned int heartbeats = 0;
    pthread_t audio_pthread = 0, camera_pthread = 0, video_pthread = 0, videorec_pthread = 0;

    sleep(3);   // 如果是被杀死重启，等待 3s 保证上一个被杀死的进程完全退出
    
    HubLog_Init(VIDEOD_APPNAME);

    ret = DB_Init(DATABASE_PATH, &db);
    if(ret < 0){
        HubLog(HUB_LOG_ERROR, "Failed to init database", false, NULL);
        goto deinit;
    }

    sa.sa_handler = QuitSignal_Handler;
    sa.sa_flags = 0;
    ret = sigaction(SIGINT, &sa, NULL);
    if(ret < 0){
        perror("Failed to set signal handler");
        HubLog(HUB_LOG_ERROR, "Failed to set signal handler", true, db);
        goto deinit;
    }
    ret = sigaction(SIGTERM, &sa, NULL);
    if(ret < 0){
        perror("Failed to set signal handler");
        HubLog(HUB_LOG_ERROR, "Failed to set signal handler", true, db);
        goto deinit;
    }

    if (epoll_fd == -1) {
        perror("epoll_create");
        HubLog(HUB_LOG_ERROR, "Failed to create epoll_fd", true, db);
        ret = epoll_fd;
        goto deinit;
    }

    // HubLog(HUB_LOG_INFO, "videod started", false, NULL);

    //创建socket
    unlink(VIDEOD_SOCKET_PATHNAME);
    video_socket_fd = socket(AF_UNIX, SOCK_DGRAM, 0);    // AF_UNIX 也可以
    if (video_socket_fd < 0) {
        perror("socket error");
        HubLog(HUB_LOG_ERROR, "Failed to create socket", true, db);
        ret = video_socket_fd;
        goto deinit;
    }

    socket_addr.sun_family = AF_UNIX;
    strncpy(socket_addr.sun_path, VIDEOD_SOCKET_PATHNAME, sizeof(socket_addr.sun_path)-1);
    //绑定
    ret = bind(video_socket_fd, (struct sockaddr *)&socket_addr, sizeof(socket_addr));    // 绑定成功，socket文件就会被创建
    if (ret < 0) {
        perror("bind error");
        HubLog(HUB_LOG_ERROR, "Failed to bind socket", true, db);
        goto deinit;
    }

    event.events = EPOLLIN;
    event.data.fd = video_socket_fd;  // fd 是需要监视的文件描述符
    ret = epoll_ctl(epoll_fd, EPOLL_CTL_ADD, video_socket_fd, &event);
    if(ret < 0){
        perror("epoll_ctl");
        HubLog(HUB_LOG_ERROR, "epoll_ctl", true, db);
        goto deinit;
    }

    set_mixer_volume_percent(AUDIO_CARD_MIXER_CONTROL, AUDIO_MIXER_OUTPUT1_VOLUME_NAME, 60);
    set_mixer_volume_percent(AUDIO_CARD_MIXER_CONTROL, AUDIO_MIXER_OUTPUT2_VOLUME_NAME, 60);

    clock_gettime(CLOCK_MONOTONIC, &time_pre);

    while(!g_quit){
        nfds = epoll_wait(epoll_fd, events, ARRAYSIZE(events), 200);
        if(nfds < 0)
            continue;
        
        for (int i = 0; i < nfds; i++) {
            if ((events[i].events & EPOLLIN) && video_socket_fd == events[i].data.fd) {
                ret = recvfrom(video_socket_fd, cjson_str, sizeof(cjson_str)-1, 0, (struct sockaddr *)&socket_addr, &socket_addr_len);
                if(ret <= 0){
                    perror("recvfrom error");
                    HubLog(HUB_LOG_ERROR, "recvfrom error", true, db);
                } 
                else {
                    cjson_str[ret] = '\0';

                    ret = CJson_Parse_Socket(object_name, action_name, &cjson_param, &cjson_is_ret, CJSON_MEMBER_BUF_LEN, cjson_str);
                    if(ret < 0){
                        HubLog(HUB_LOG_WARN, "CJson_Parse_Socket error", true, db);
                    }

                    if(strcmp(object_name, VIDEOD_AUDIO_OBJECT_NAME) == 0){
                        if(strcmp(action_name, VIDEOD_AUDIO_ACTION_SET_TIME) == 0){
                            if(atomic_load(&g_Audio_Status) != VIDEOD_PARAM_STOP && !g_audio_thread_quit && cjson_param >= 0){
                                atomic_store(&g_AudioPlay_SecondsChanged, cjson_param);
                                continue;
                            }
                        }

                        if(((cjson_param & VIDEOD_PARAM_STATUS_MASK)) > VIDEOD_PARAM_RESUME)
                            continue;
                        if(((cjson_param & VIDEOD_PARAM_MODE_MASK)) > VIDEOD_PARAM_RECORD_TO_PLAY_MODE)
                            continue;

                        static uint8_t path[CJSON_MEMBER_BUF_LEN];
                        memcpy(path, action_name, CJSON_MEMBER_BUF_LEN);

                        if((cjson_param & VIDEOD_PARAM_STATUS_MASK) == VIDEOD_PARAM_START){
                            if(audio_pthread){
                                atomic_store(&g_Audio_Status, VIDEOD_PARAM_STOP);
                                g_audio_thread_quit = 1;
                                if(audio_pthread){
                                    ret = pthread_join(audio_pthread, NULL);
                                    if(ret < 0){
                                        HubLog(HUB_LOG_ERROR, "Failed to join thread", true, db);
                                    }

                                    audio_pthread = 0;
                                }
                                g_audio_thread_quit = 0;
                            }

                            if(video_pthread){
                                g_video_thread_quit = 1;
                                ret = pthread_join(video_pthread, NULL);
                                if(ret < 0)
                                    HubLog(HUB_LOG_ERROR, "Failed to join thread", true, db);
                                g_video_thread_quit = 0;
                                video_pthread = 0;
                            }

                            if(videorec_pthread){
                                g_videorec_thread_quit = 1;
                                ret = pthread_join(videorec_pthread, NULL);
                                if(ret < 0)
                                    HubLog(HUB_LOG_ERROR, "Failed to join thread", true, db);
                                g_videorec_thread_quit = 0;
                                videorec_pthread = 0;
                            }

                            atomic_store(&g_Audio_Status, (cjson_param & VIDEOD_PARAM_STATUS_MASK));
                            atomic_store(&g_Audio_Mode, (cjson_param & VIDEOD_PARAM_MODE_MASK));
                            
                            // 创建线程处理 audio
                            ret = pthread_create(&audio_pthread, NULL, Audio_Thread, path);
                            if(ret < 0){
                                HubLog(HUB_LOG_ERROR, "Failed to create audio thread", true, db);
                                g_audio_thread_quit = 0;
                                audio_pthread = 0;
                            }
                        }
                        else{
                            atomic_store(&g_Audio_Status, (cjson_param & VIDEOD_PARAM_STATUS_MASK));
                            atomic_store(&g_Audio_Mode, (cjson_param & VIDEOD_PARAM_MODE_MASK));
                        }
                    }
                    else if(strcmp(object_name, VIDEOD_CAMERA_OBJECT_NAME) == 0){
                        if(((cjson_param & VIDEOD_PARAM_STATUS_MASK)) > VIDEOD_PARAM_START)
                            continue;
                        if(((cjson_param & VIDEOD_PARAM_MODE_MASK)) > VIDEOD_PARAM_CAPTURE_HIGH_Q_MODE)
                            continue;

                        static uint8_t path[CJSON_MEMBER_BUF_LEN];
                        memcpy(path, action_name, CJSON_MEMBER_BUF_LEN);

                        atomic_store(&g_Camera_Status, (cjson_param & VIDEOD_PARAM_STATUS_MASK));
                        atomic_store(&g_Camera_Mode, (cjson_param & VIDEOD_PARAM_MODE_MASK));
                        // printf("g_Camera_Status = %d, g_Camera_Mode = %d\r\n", atomic_load(&g_Camera_Status), atomic_load(&g_Camera_Mode));
                        if(g_Camera_Status == VIDEOD_PARAM_START && !camera_pthread){

                            if(videorec_pthread){
                                g_videorec_thread_quit = 1;
                                ret = pthread_join(videorec_pthread, NULL);
                                if(ret < 0)
                                    HubLog(HUB_LOG_ERROR, "Failed to join thread", true, db);
                                g_videorec_thread_quit = 0;
                                videorec_pthread = 0;
                            }
                            atomic_store(&g_Camera_Status, (cjson_param & VIDEOD_PARAM_STATUS_MASK));
                            atomic_store(&g_Camera_Mode, (cjson_param & VIDEOD_PARAM_MODE_MASK));
                            // 创建线程处理 camera
                            ret = pthread_create(&camera_pthread, NULL, Camera_Thread, path);
                            if(ret < 0){
                                HubLog(HUB_LOG_ERROR, "Failed to create camera thread", true, db);
                                g_camera_thread_quit = 0;
                                camera_pthread = 0;
                            }
                        }
                    }
                    else if(strcmp(object_name, VIDEOD_VIDEO_OBJECT_NAME) == 0){
                        if(strcmp(action_name, VIDEOD_VIDEO_ACTION_SET_TIME) == 0){
                            if(atomic_load(&g_Video_Status) != VIDEOD_PARAM_STOP && !g_video_thread_quit && cjson_param >= 0){
                                atomic_store(&g_VideoPlay_SecondsChanged, cjson_param);
                                continue;
                            }
                        }

                        if(((cjson_param & VIDEOD_PARAM_STATUS_MASK)) > VIDEOD_PARAM_RESUME)
                            continue;

                        static uint8_t path[CJSON_MEMBER_BUF_LEN];
                        memcpy(path, action_name, CJSON_MEMBER_BUF_LEN);

                        atomic_store(&g_Video_Status, (cjson_param & VIDEOD_PARAM_STATUS_MASK));
                        // printf("g_Camera_Status = %d, g_Camera_Mode = %d\r\n", atomic_load(&g_Camera_Status), atomic_load(&g_Camera_Mode));
                        if(g_Video_Status == VIDEOD_PARAM_START){
                            if(video_pthread){
                                atomic_store(&g_Video_Status, VIDEOD_PARAM_STOP);
                                g_video_thread_quit = 1;
                                if(video_pthread){
                                    ret = pthread_join(video_pthread, NULL);
                                    if(ret < 0){
                                        HubLog(HUB_LOG_ERROR, "Failed to join thread", true, db);
                                    }

                                    video_pthread = 0;
                                }
                                g_video_thread_quit = 0;
                            }
                            if(audio_pthread){
                                g_audio_thread_quit = 1;
                                ret = pthread_join(audio_pthread, NULL);
                                if(ret < 0)
                                    HubLog(HUB_LOG_ERROR, "Failed to join thread", true, db);
                                g_audio_thread_quit = 0;
                                audio_pthread = 0;
                            }

                            atomic_store(&g_Video_Status, (cjson_param & VIDEOD_PARAM_STATUS_MASK));
                            ret = pthread_create(&video_pthread, NULL, VideoPlay_Thread, path);
                            if(ret < 0){
                                HubLog(HUB_LOG_ERROR, "Failed to create video thread", true, db);
                                g_video_thread_quit = 0;
                                video_pthread = 0;
                            }
                        }
                    }
                    else if(strcmp(object_name, VIDEOD_VIDEO_RECORD_OBJECT_NAME) == 0){
                        if(((cjson_param & VIDEOD_PARAM_STATUS_MASK)) > VIDEOD_PARAM_RESUME)
                            continue;

                        static uint8_t path[CJSON_MEMBER_BUF_LEN];
                        memcpy(path, action_name, CJSON_MEMBER_BUF_LEN);

                        atomic_store(&g_VideoRec_Status, (cjson_param & VIDEOD_PARAM_STATUS_MASK));
                        // printf("g_Camera_Status = %d, g_Camera_Mode = %d\r\n", atomic_load(&g_Camera_Status), atomic_load(&g_Camera_Mode));
                        if(g_VideoRec_Status == VIDEOD_PARAM_START){
                            if(videorec_pthread){
                                atomic_store(&g_VideoRec_Status, VIDEOD_PARAM_STOP);
                                g_videorec_thread_quit = 1;
                                if(videorec_pthread){
                                    ret = pthread_join(videorec_pthread, NULL);
                                    if(ret < 0){
                                        HubLog(HUB_LOG_ERROR, "Failed to join thread", true, db);
                                    }

                                    videorec_pthread = 0;
                                }
                                g_videorec_thread_quit = 0;
                            }

                            if(camera_pthread){
                                g_camera_thread_quit = 1;
                                ret = pthread_join(camera_pthread, NULL);
                                if(ret < 0)
                                    HubLog(HUB_LOG_ERROR, "Failed to join thread", true, db);
                                g_camera_thread_quit = 0;
                                camera_pthread = 0;
                            }

                            if(audio_pthread){
                                g_audio_thread_quit = 1;
                                ret = pthread_join(audio_pthread, NULL);
                                if(ret < 0)
                                    HubLog(HUB_LOG_ERROR, "Failed to join thread", true, db);
                                g_audio_thread_quit = 0;
                                audio_pthread = 0;
                            }

                            // 创建线程处理 record
                            atomic_store(&g_VideoRec_Status, (cjson_param & VIDEOD_PARAM_STATUS_MASK));
                            ret = pthread_create(&videorec_pthread, NULL, VideoRecord_Thread, path);
                            if(ret < 0){
                                HubLog(HUB_LOG_ERROR, "Failed to create video thread", true, db);
                                g_videorec_thread_quit = 0;
                                videorec_pthread = 0;
                            }
                        }
                    }
                }
            }
        }

        if(g_audio_thread_quit && camera_pthread){
            ret = pthread_join(audio_pthread, NULL);
            if(ret < 0){
                HubLog(HUB_LOG_ERROR, "Failed to join thread", true, db);
            }

            audio_pthread = 0;
            g_audio_thread_quit = 0;
            atomic_store(&g_Audio_Status, 0);
            atomic_store(&g_Audio_Mode, 0);
        }

        if(g_camera_thread_quit && camera_pthread){
            ret = pthread_join(camera_pthread, NULL);
            if(ret < 0){
                HubLog(HUB_LOG_ERROR, "Failed to join thread", true, db);
            }

            camera_pthread = 0;
            g_camera_thread_quit = 0;
            atomic_store(&g_Camera_Status, 0);
            atomic_store(&g_Camera_Mode, 0);
        }

        if(g_video_thread_quit && video_pthread){
            ret = pthread_join(video_pthread, NULL);
            if(ret < 0){
                HubLog(HUB_LOG_ERROR, "Failed to join thread", true, db);
            }

            video_pthread = 0;
            g_video_thread_quit = 0;
            atomic_store(&g_Video_Status, 0);
        }

        if(g_videorec_thread_quit && videorec_pthread){
            ret = pthread_join(videorec_pthread, NULL);
            if(ret < 0){
                HubLog(HUB_LOG_ERROR, "Failed to join thread", true, db);
            }

            videorec_pthread = 0;
            g_videorec_thread_quit = 0;
            atomic_store(&g_VideoRec_Status, 0);
        }

        clock_gettime(CLOCK_MONOTONIC, &time_now);
        // printf("time_now.tv_sec: %ld, time_pre.tv_sec: %ld, diff: %ld\r\n", time_now.tv_sec, time_pre.tv_sec, time_now.tv_sec - time_pre.tv_sec);
        if(time_now.tv_sec - time_pre.tv_sec > 0){
            ret = CJson_SocketSend(WATCHDOGD_OBJECT_VIDEOD_NAME, WATCHDOGD_ACTION_HEARTBEAT, heartbeats++, false, video_socket_fd, WATCHDOGD_SOCKET_PATHNAME);
            if(ret < 0)
                HubLog(HUB_LOG_ERROR, "HeartBeat send failed", true, db);

            clock_gettime(CLOCK_MONOTONIC, &time_pre);
        }
    }

deinit:
    g_quit = 1;

    atomic_store(&g_Audio_Status, VIDEOD_PARAM_STOP);
    atomic_store(&g_Audio_Mode, 0);
    g_audio_thread_quit = 1;

    atomic_store(&g_Camera_Status, VIDEOD_PARAM_STOP);
    atomic_store(&g_Camera_Mode, 0);
    g_camera_thread_quit = 1;

    atomic_store(&g_Video_Status, VIDEOD_PARAM_STOP);
    g_video_thread_quit = 1;

    atomic_store(&g_VideoRec_Status, VIDEOD_PARAM_STOP);
    g_videorec_thread_quit = 1;

    int ret_pthread;
    if(audio_pthread){
        ret_pthread = pthread_join(audio_pthread, NULL);
        if(ret_pthread < 0){
            HubLog(HUB_LOG_ERROR, "Failed to join thread", true, db);
            ret = ret_pthread;
        }
    }

    if(camera_pthread){
        ret_pthread = pthread_join(camera_pthread, NULL);
        if(ret_pthread < 0){
            HubLog(HUB_LOG_ERROR, "Failed to join thread", true, db);
            ret = ret_pthread;
        }
    }

    if(video_pthread){
        ret_pthread = pthread_join(video_pthread, NULL);
        if(ret_pthread < 0){
            HubLog(HUB_LOG_ERROR, "Failed to join thread", true, db);
            ret = ret_pthread;
        }
    }

    if(videorec_pthread){
        ret_pthread = pthread_join(videorec_pthread, NULL);
        if(ret_pthread < 0){
            HubLog(HUB_LOG_ERROR, "Failed to join thread", true, db);
            ret = ret_pthread;
        }
    }

    HubLog(HUB_LOG_WARN, "videod exit", false, NULL);
    HubLog(HUB_LOG_WARN, "videod exit", true, db);
    DB_DeInit(db);
    HubLog_DeInit();
    return ret;
}


