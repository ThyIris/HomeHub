#ifndef __HUB_H
#define __HUB_H

#define _GNU_SOURCE

#include <stdint.h>
#include <linux/const.h>
#include <pthread.h>
#include <signal.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <pthread.h>
#include <string.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <sys/mman.h>
#include <stdio.h>
#include <unistd.h>
#include <errno.h>
#include <stdbool.h>
#include <poll.h>
#include <sys/epoll.h>
#include <linux/iio/events.h>
#include <time.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <sys/wait.h>
#include <linux/input.h>
#include <stdatomic.h>
#include <linux/videodev2.h>
#include <linux/fb.h>
#include <dirent.h>
#include <sys/mount.h>
#include <linux/fs.h>
#include <ctype.h>

#define HUBCORE_APPNAME                     "/app/hubcore"
#define CTRLD_APPNAME                       "/app/ctrld"
#define SENSORD_APPNAME                     "/app/sensord"
#define WATCHDOGD_APPNAME                   "/app/watchdogd"
#define VIDEOD_APPNAME                      "/app/videod"
#define GUID_APPNAME                        "/app/guid"
#define OTAAGENT_APPNAME                    "/app/otaagent"

#define HUB_MAGIC                           0x48554233U

#define ARRAYSIZE(arr)                      (sizeof(arr) / sizeof((arr)[0]))

#define SENSOR_DATA_SHM_NAME                "/sensor_data_shm"

#define IIO_DEVICES_PATH_BASE               "/sys/bus/iio/devices/"

#define DHT11_NAME                          "lqf,dht11"
#define DHT11_MASK                          _BITUL(0)
#define AP3216C_NAME                        "AP3216C-lqf"
#define AP3216C_MASK                        _BITUL(1)
#define ICM20608_NAME                       "ICM20608-lqf"
#define ICM20608_MASK                       _BITUL(2)

#define HUMIDITY_INPUT_NAME                 "in_humidityrelative_input"
#define TEMP_INPUT_NAME                     "in_temp_input"
#define INTENSITY_CLEAR_INPUT_NAME          "in_intensity_clear_input"
#define INTENSITY_CLEAR_SCALE_NAME          "in_intensity_clear_scale"
#define INTENSITY_IR_INPUT_NAME             "in_intensity_ir_input"
#define PROXIMITY_INPUT_NAME                "in_proximity_input"
#define PROXIMITY_SCALE_NAME                "in_proximity_scale"
#define ACCEL_X_INPUT_NAME                  "in_accel_x_input"
#define ACCEL_Y_INPUT_NAME                  "in_accel_y_input"
#define ACCEL_Z_INPUT_NAME                  "in_accel_z_input"
#define ANGLVEL_X_INPUT_NAME                "in_anglvel_x_input"
#define ANGLVEL_Y_INPUT_NAME                "in_anglvel_y_input"
#define ANGLVEL_Z_INPUT_NAME                "in_anglvel_z_input"
#define ACCEL_SCALE_NAME                    "in_accel_scale"
#define ANGLVEL_SCALE_NAME                  "in_anglvel_scale"
#define TEMP_SCALE_NAME                     "in_temp_scale"

#define SAMPLING_FREQUENCY_NAME             "sampling_frequency"

#define BARRIER_DETECT_PATH                 "/dev/barrier_detect"
#define BARRIER_DETECT_MASK                 _BITUL(3)
#define MQ2_PATH                            "/dev/mq2"
#define MQ2_MASK                            _BITUL(4)
#define ICM20608_PATH_BASE                  "/dev/iio:device"
#define ICM20608_DEV_MASK                   _BITUL(5)

#define DHT11_HUMIDITY_VALID_MASK           _BITUL(0)
#define DHT11_TEMP_VALID_MASK               _BITUL(1)
#define AP3216C_CLEAR_VALID_MASK            _BITUL(2)
#define AP3216C_IR_VALID_MASK               _BITUL(3)
#define AP3216C_PROX_VALID_MASK             _BITUL(4)
#define ICM20608_ACCEL_X_VALID_MASK         _BITUL(5)
#define ICM20608_ACCEL_Y_VALID_MASK         _BITUL(6)
#define ICM20608_ACCEL_Z_VALID_MASK         _BITUL(7)
#define ICM20608_ANGLVEL_X_VALID_MASK       _BITUL(8)
#define ICM20608_ANGLVEL_Y_VALID_MASK       _BITUL(9)
#define ICM20608_ANGLVEL_Z_VALID_MASK       _BITUL(10)
#define ICM20608_TEMP_VALID_MASK            _BITUL(11)
#define BARRIER_DETECT_VALID_MASK           _BITUL(12)
#define MQ2_VALID_MASK                      _BITUL(13)
#define ICM20608_ALL_VALID_MASK             _BITUL(14)
#define MQ2_OVERRUN_VALID_MASK              _BITUL(15)
#define BLOCKED_FIRST_VALID_MASK            _BITUL(16)
#define KEY_INPUT_VALID_MASK                _BITUL(17)
#define ACCEL_OVERRUN_VALID_MASK            _BITUL(18)
#define ASPPRO_READDATA_VALID_MASK          _BITUL(19)

#define BARRIER_DETECT_SIG                  (SIGRTMIN+4)
#define MQ2_SIG                             (SIGRTMIN+5)

#define SENSORD_PIPE_PATHNAME               "/tmp/sensord.pipe"

#define CJSON_KEY_OBJECT_NAME               "object"
#define CJSON_KEY_ACTION_NAME               "action"
#define CJSON_KEY_PARAM_NAME                "param"
#define CJSON_KEY_ISRET_NAME                "is_ret"

#define CJSON_BUF_LEN                       512
#define CJSON_MEMBER_BUF_LEN                256

#define HUBCORE_SOCKET_PATHNAME             "/tmp/hubcore.socket"
#define CTRLD_SOCKET_PATHNAME               "/tmp/ctrld.socket"
#define WATCHDOGD_SOCKET_PATHNAME           "/tmp/watchdogd.socket"
#define VIDEOD_SOCKET_PATHNAME              "/tmp/videod.socket"
#define GUID_SOCKET_PATHNAME                "/tmp/guid.socket"
#define GUID_CMD_SOCKET_PATHNAME            "/tmp/guidcmd.socket"

#define CTRLD_INTENSITY_SCALE_OBJECT_NAME   "AP3216C_IntensityScale"
#define CTRLD_PROXIMITY_SCALE_OBJECT_NAME   "AP3216C_ProximityScale"
#define CTRLD_ACCEL_SCALE_OBJECT_NAME       "ICM20608_AccelScale"
#define CTRLD_ANGLVEL_SCALE_OBJECT_NAME     "ICM20608_AnglvelScale"
#define CTRLD_ACTION_SET_SCALE              "set_scale"

#define CTRLD_ICM20608_FREQ_OBJECT_NAME     "ICM20608_SamplingFrequency"
#define CTRLD_ACTION_SET_FREQUENCY          "set_frequency"

#define BACKLIGHT_PATH                      "/dev/backlight"
#define LIGHTSTRIP_PATH                     "/dev/light_strip"

#define HEADPHONE_VOICE_OBJECT_NAME         "HeadphoneVoice"
#define SPEAKER_VOICE_OBJECT_NAME           "SpeakerVoice"
#define CTRLD_LIGHTSTRIP_OBJECT_NAME        "LightStrip"
#define CTRLD_ACTION_SET_VALUE              "set_value"

#define CTRLD_BACKLIGHT_OBJECT_NAME         "Backlight"
#define CTRLD_ACTION_SET_VALUE              "set_value"
#define CTRLD_ACTION_SET_AUTO               "set_auto"

#define CTRLD_MQ2_OBJECT_NAME               "MQ2"
#define CTRLD_ACTION_SET_THRESHOLD          "set_threshold"

#define BEEP_PATH                           "/dev/beep"
#define ASPPRO_PATH                         "/dev/asppro"

#define CTRLD_BEEP_OBJECT_NAME              "Beep"
#define CTRLD_ACTION_RING                   "ring"
#define CTRLD_ACTION_SET_INTERVAL_MS        "set_interval_ms"
#define CTRLD_ACTION_SET_TIMES              "set_times"

#define CTRLD_ASPPRO_OBJECT_NAME            "ASPPRO"
#define CTRLD_ACTION_SEND_COMMAND           "send_command"

#define IOC_MAGIC                           'x'
// 无参数命令，使用 _IO
#define CMD_BEEP_RING                       _IO(IOC_MAGIC, 0)
// 传递 unsigned long 类型的值，使用 _IOW。注意第三个参数是类型，不是变量名
#define CMD_BEEP_SET_INTERVAL_MS            _IOW(IOC_MAGIC, 1, unsigned long)
#define CMD_BEEP_SET_TIMES                  _IOW(IOC_MAGIC, 2, unsigned long)
#define CMD_ASPPRO_SEND_COMMAND             _IOW(IOC_MAGIC, 3, unsigned long)

#define ASPPRO_CMD_TYPE_MASK           0xFF00
#define ASPPRO_CMD_VALUE_MASK          0x00FF

#define ASPPRO_CMD_VOICE_DETECT_ENABLE 0x0100
#define ASPPRO_CMD_MQ2_OVERRUN         0x0200
#define ASPPRO_CMD_SCHEDULE            0x0300

#define ASPPRO_CMD_LIGHTSTRIP_ON       0x1000
#define ASPPRO_CMD_MUSIC_ON            0x2000
#define ASPPRO_CMD_CAMERA_CAPTURE      0x3000

#define WATCHDOGD_OBJECT_HUBCORE_NAME       HUBCORE_APPNAME
#define WATCHDOGD_OBJECT_SENSORD_NAME       SENSORD_APPNAME
#define WATCHDOGD_OBJECT_CTRLD_NAME         CTRLD_APPNAME
#define WATCHDOGD_OBJECT_VIDEOD_NAME        VIDEOD_APPNAME
#define WATCHDOGD_OBJECT_GUID_NAME          GUID_APPNAME
#define WATCHDOGD_OBJECT_OTAAGENT_NAME      OTAAGENT_APPNAME
#define WATCHDOGD_ACTION_HEARTBEAT          "heartbeat"

#define HEARTBEAT_TIMEOUT_SECONDS           15

#define DATABASE_PATH                       "/data/hub.db"

#define SQLITE_SENSOR_LOG_TABLE_NAME        "sensor_log"
#define SQLITE_EVENT_LOG_TABLE_NAME         "event_log"
#define SQLITE_DEVICE_STATUS_TABLE_NAME     "device_status"

#define SENSOR_TO_DB_1S_COUNTS              60

#define MAX_DEVICES                         32
#define INPUT_EVENT_PATH                    "/dev/input/event%d"
#define KEY_INPUT_NAME                      "lqf_key"

#define TAP_INTERVAL_THRESHOLD_NS           500000000
#define TAP_DEBOUNCE_NS                     100000000

// Enable or disable SSL/TLS connection (1 for SSL/TLS, 0 for TCP)
#define MQTT_USE_SSL 1

#if MQTT_USE_SSL
#define MQTT_ADDRESS "ssl://f2113352.ala.cn-hangzhou.emqxsl.cn:8883"
#else
#define MQTT_ADDRESS "tcp://f2113352.ala.cn-hangzhou.emqxsl.cn:1883"
#endif

#define MQTT_USERNAME                       "IMX6ULL"
#define MQTT_PASSWORD                       "12345liu"
#define MQTT_CLIENTID                       "I.MX6ULL"
#define MQTT_QOS                            1
#define MQTT_TIMEOUT                        500L
#define MQTT_DISCONNECT_TIMEOUT             10000L
#define MQTT_STATUS_TOPIC                   "homehub/imx6ull/status"
#define MQTT_TELEMETRY_TOPIC                "homehub/imx6ull/telemetry"
#define MQTT_TELEMETRY_PIC_TOPIC            "homehub/imx6ull/telemetry/pic"
#define MQTT_CMD_TOPIC                      "homehub/imx6ull/cmd"
#define MQTT_KEEPALIVE_INTERVAL             60
#define WILL_ON                             1
#define WILL_PAYLOAD                        "offline"
#define ONLINE_PAYLOAD                      "online"

#define VIDEOD_PARAM_STATUS_MASK            0x0F
#define VIDEOD_PARAM_STATUS_OFFSET          0x00
#define VIDEOD_PARAM_MODE_MASK              0xF0
#define VIDEOD_PARAM_MODE_OFFSET            0x04

#define VIDEOD_AUDIO_OBJECT_NAME            "Audio"
#define VIDEOD_AUDIO_ACTION_REC_PATH        "/data/record/"
#define VIDEOD_AUDIO_ACTION_GET_TIME        "GetTime"
#define VIDEOD_AUDIO_ACTION_SET_TIME        "SetTime"
#define VIDEOD_PARAM_PLAY_MODE              0x10
#define VIDEOD_PARAM_RECORD_MODE            0x20
#define VIDEOD_PARAM_RECORD_TO_PLAY_MODE    0x40

#define VIDEOD_CAMERA_OBJECT_NAME           "Camera"
#define VIDEOD_CAMERA_ACTION_PIC_PATH       "/data/album/"
#define VIDEOD_PARAM_DISPLAY_MODE           0x10
#define VIDEOD_PARAM_CAPTURE_LOCAL_MODE     0x20
#define VIDEOD_PARAM_CAPTURE_HIGH_Q_MODE    0x40

#define VIDEOD_VIDEO_OBJECT_NAME            "Video"
#define VIDEOD_VIDEO_ACTION_GET_TIME        "GetTime"
#define VIDEOD_VIDEO_ACTION_SET_TIME        "SetTime"
#define VIDEOD_VIDEO_RECORD_OBJECT_NAME     "Video_Record"
#define VIDEOD_VIDEO_RECORD_ACTION_PIC_PATH "/data/video/"

#define VIDEOD_PARAM_STOP                   0x00
#define VIDEOD_PARAM_START                  0x01
#define VIDEOD_PARAM_PAUSE                  0x02
#define VIDEOD_PARAM_RESUME                 0x03

#define AUDIO_CARD_MIXER_CONTROL            "hw:1"
#define ALSA_CARD_DEVICE                    "hw:1,1"
#define AUDIO_MIXER_OUTPUT1_VOLUME_NAME     "Output 1"
#define AUDIO_MIXER_OUTPUT2_VOLUME_NAME     "Output 2"

#define AUDIO_RECORD_CHANNELS               2
#define AUDIO_RECORD_SAMPLE_RATE            48000

#define CAMERA_DEVICE                       "/dev/video1"
#define SCREEN_WIDTH                         1024
#define SCREEN_HEIGHT                        600
#define CAMERA_BUFFER_NUM                    32

#define LCD_FB_DEVICE                       "/dev/fb0"

#define PXP_DEVICE                          "/dev/video0"
#define PXP_BUFFER_NUM                      2

#define MQTT_PIC_CAPTURE_PATH               "/tmp/mqtt_capture.jpg"

#define VIDEO_OUT_SAMPLE_RATE               48000
#define VIDEO_OUT_CHANNELS                  2
#define VIDEO_OUT_BYTES_PER_SAMPLE          2
#define VIDEO_FRAME_BYTES                   (VIDEO_OUT_CHANNELS * VIDEO_OUT_BYTES_PER_SAMPLE)

#define FPS_DEBUG                           0
#define VIDEO_FORCE_SOFTWARE_CONVERT        1

#define VIDIO_RECORD_WIDTH                  320
#define VIDIO_RECORD_HEIGHT                 240

#define VIDIO_RECORD_SAMPLE_RATE            16000
#define VIDIO_RECORD_CHANNELS               2
#define VIDIO_RECORD_BYTES_PER_SAMPLE       2                                    /* 采集端 S16 每采样字节数 */
#define VIDIO_RECORD_FRAME_BYTES            (VIDIO_RECORD_CHANNELS * VIDIO_RECORD_BYTES_PER_SAMPLE)         /* 采集端 1 个采样点（多声道合计）字节数 */

#define VIDIO_RECORD_DEFAULT_FPS_TIMEBASE_NUM   1
#define VIDIO_RECORD_DEFAULT_FPS_TIMEBASE_DEN   15

#define VIDEO_RECORD_FORCE_SOFTWARE_CONVERT 1

#define VIDEO_WIN_X 16
#define VIDEO_WIN_Y 64
#define VIDEO_WIN_W 752
#define VIDEO_WIN_H 412

#define WALLPAPER_PATH "/data/background/wallpaper.png"

#define MUSIC_DIR "/data/music"
#define ALBUM_DIR "/data/album"
#define NOTES_DIR "/data/notes"
#define RECORD_DIR "/data/record"
#define VIDEO_DIR "/data/video"
#define VIDEO_THUMB_SUBDIR "video_cover"

#define SCHEDULE_DIR "/data/schedule"
#define SCHEDULE_FILE  "schedule.json"

#define LOCAL_BASE_DIR "/data"
#define EXTERNAL_BASE_DIR "/mnt/external"
#define SUBDIR_ALBUM    "album"
#define SUBDIR_MUSIC    "music"
#define SUBDIR_RECORD   "record"
#define SUBDIR_VIDEO    "video"
#define SUBDIR_NOTE     "notes"
#define SUBDIR_DB       "."

#define OTA_OBJECT_NAME                     "OTA"
#define OTA_ACTION_CHECK_UPDATE             "check_update"

#define OTA_SERVER_HTTP_URL                 "http://192.168.10.100:8080/OTA/"
#define OTA_SERVER_LATEST_JSON              "latest.json"
#define LOCAL_VERSION_JSON_PATH             "/data/local_version.json"
#define OTA_WORK_DIR                        "/data/ota_tmp"

#define OTA_PACKET_JSON_VERSION             "version"
#define OTA_PACKET_JSON_BUILD_TIME          "build_time"
#define OTA_PACKET_JSON_PACKAGE             "package"
#define OTA_PACKET_JSON_SHA256              "sha256"

#define OTA_MANIFEST_FILENAME               "manifest.json"
#define OTA_PROC_CMDLINE_PATH               "/proc/cmdline"

/* MMC 设备前缀与分区编号宏（可按实际硬件修改） */
#define OTA_MMC_DEV_PREFIX                  "mmcblk1"
#define OTA_BOOT_PART_NUM                   1
#define OTA_ROOTFS_PART_A                   2
#define OTA_ROOTFS_PART_B                   3

/* 挂载点与备份目录宏 */
#define OTA_BOOT_MOUNT_DIR                  "/mnt/tmp"
#define OTA_BOOT_BACKUP_DIR                 "/data/ota_boot_backup"

/* U-Boot 环境变量名与目标值宏 */
#define OTA_UBOOT_ENV_ROOTFS_PART           "rootfs_part"
#define OTA_UBOOT_ENV_ROOTFS_PART_BACKUP    "rootfs_part_backup"
#define OTA_UBOOT_ENV_UPGRADE_AVAIL         "upgrade_available"
#define OTA_UBOOT_ENV_BOOTCOUNT             "bootcount"
#define OTA_UBOOT_ENV_BOOTLIMIT             "bootlimit"

#define OTA_UBOOT_VAL_UPGRADE_AVAIL         "1"
#define OTA_UBOOT_VAL_BOOTCOUNT             "0"
#define OTA_UBOOT_VAL_BOOTLIMIT             "3"

#define OTA_ZIMAGE_FILENAME                 "zImage"
#define OTA_DTB_FILENAME                    "imx6ull-lqf.dtb"

#define OTA_TEST                            0

#define RESTART_WAIT_MULTIPLIER             4

#define OTA_CHECK_INTERVAL_SEC              (60*5)

#define LOCAL_VERSION_BACKUP_JSON_PATH      LOCAL_VERSION_JSON_PATH ".bak"

typedef struct {
    uint32_t magic;
    unsigned int status;
    unsigned int valid;
    double humidity, temperature;
    double intensity_clear;
    int intensity_ir, proximity;
    unsigned int mq2_percent;
    int blocked;
    double accel_x, accel_y, accel_z;
    double gyro_x, gyro_y, gyro_z;
    double icm_temp;
    int16_t accel_x_raw, accel_y_raw, accel_z_raw;
    int16_t gyro_x_raw, gyro_y_raw, gyro_z_raw;
    int16_t temp_raw;
    int64_t icm_raw_timestamp;
    bool mq2_overrun, first_blocked;
    pthread_mutex_t lock;
} SensorData_t;

typedef struct {
    double humidity, temperature;
    double intensity_clear;
    int intensity_ir, proximity;
    unsigned int mq2_percent;
    int blocked;
    double accel_x, accel_y, accel_z;
    double gyro_x, gyro_y, gyro_z;
    double icm_temp;
    int16_t accel_x_raw, accel_y_raw, accel_z_raw;
    int16_t gyro_x_raw, gyro_y_raw, gyro_z_raw;
    int16_t temp_raw;
    int64_t icm_raw_timestamp;
    bool mq2_overrun, first_blocked;
} SensorDataLocal_t;

typedef struct {
    char *action_name;
    unsigned int ioctl_cmd;
} CtrldActionIoctl_t;

typedef struct {
    char *object_name;
    char *dev_node_name;
    bool is_iio_device;
    char *channel_name;
    char *action_wr_name;
    CtrldActionIoctl_t *action_ioctl;
    unsigned int action_ioctl_num;
} CtrldInfo_t;

typedef enum {
    HUB_LOG_DEBUG,
    HUB_LOG_INFO,
    HUB_LOG_WARN,
    HUB_LOG_ERROR
} HubLog_Level_t;

typedef struct {
    pid_t pid;
    char *name;
    // HubLogger_t *next;
} HubLogger_t;

typedef enum {
    HB_STATE_NORMAL = 0,
    HB_STATE_WAIT_SOFT_RESTART
} HbRecoverState_t;

typedef struct {
    char *socket_path;
    char *object_name;                 // 既是对象名，也是应用路径
    struct timespec heartbeat_time;
    bool active;                       // [新增] 收到首次心跳后置 true，开始监视
    HbRecoverState_t state;            // [新增] 当前恢复状态
    struct timespec recover_start_time;// [新增] 进入等待重启后心跳的起始时间
} Heartbeat_t;

typedef struct {
    uint8_t        *buf;
    size_t          cap;        /* 总字节容量 */
    size_t          read_pos;   /* 读指针 */
    size_t          write_pos;  /* 写指针 */
    size_t          used;       /* 当前有效字节数 */
    pthread_mutex_t mtx;
} RingBuffer_t;

typedef struct {
    RingBuffer_t rb;
    uint64_t     played_bytes; /* 音频已播放字节数，用来做音视频同步主时钟 */
} VP_AudioCtx_t;

typedef struct {
    RingBuffer_t rb;
    uint64_t     captured_bytes; /* 已写入环形缓冲区的有效音频字节数，用于算音频 PTS */
} VRec_AudioCtx_t;

typedef struct {
    unsigned int width;
    unsigned int height;
    unsigned int pixelformat;
} PicFmt_t;

#endif