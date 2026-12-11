#include "iio_rw.h"

static IIO_Channel_t g_dht11_channels[] = {
    { .input_channel_name = HUMIDITY_INPUT_NAME },
    { .input_channel_name = TEMP_INPUT_NAME },
};

static IIO_Channel_t g_ap3216c_channels[] = {
    { .input_channel_name = INTENSITY_CLEAR_INPUT_NAME, .scale_channel_name = INTENSITY_CLEAR_SCALE_NAME, .scale_channel_oflags = O_RDWR },
    { .input_channel_name = INTENSITY_IR_INPUT_NAME },
    { .input_channel_name = PROXIMITY_INPUT_NAME, .scale_channel_name = PROXIMITY_SCALE_NAME, .scale_channel_oflags = O_RDWR },    // 此节点驱动侧需要修改
};

static IIO_Channel_t g_icm20608_channels[] = {
    { .input_channel_name = ACCEL_X_INPUT_NAME, .scale_channel_name = ACCEL_SCALE_NAME, .scale_channel_oflags = O_RDWR },
    { .input_channel_name = ACCEL_Y_INPUT_NAME, .scale_channel_name = ACCEL_SCALE_NAME, .scale_channel_oflags = O_RDWR },
    { .input_channel_name = ACCEL_Z_INPUT_NAME, .scale_channel_name = ACCEL_SCALE_NAME, .scale_channel_oflags = O_RDWR },
    { .input_channel_name = ANGLVEL_X_INPUT_NAME, .scale_channel_name = ANGLVEL_SCALE_NAME, .scale_channel_oflags = O_RDWR },
    { .input_channel_name = ANGLVEL_Y_INPUT_NAME, .scale_channel_name = ANGLVEL_SCALE_NAME, .scale_channel_oflags = O_RDWR },
    { .input_channel_name = ANGLVEL_Z_INPUT_NAME, .scale_channel_name = ANGLVEL_SCALE_NAME, .scale_channel_oflags = O_RDWR },
    { .input_channel_name = TEMP_INPUT_NAME, .scale_channel_name = TEMP_SCALE_NAME, .scale_channel_oflags = O_RDONLY },
};

static IIO_Control_Channel_t g_icm20608_control_channels[] = {
    { .name = SAMPLING_FREQUENCY_NAME, .oflags = O_RDWR },
};

static IIO_Info_t iio_infos[] = {
    {
        .name = DHT11_NAME,
        .id = NO_DEVICE_ID,
        .status_mask = DHT11_MASK,
        .channels = g_dht11_channels,
        .channel_num = ARRAYSIZE(g_dht11_channels),
    },
    {
        .name = AP3216C_NAME,
        .id = NO_DEVICE_ID,
        .status_mask = AP3216C_MASK,
        .channels = g_ap3216c_channels,
        .channel_num = ARRAYSIZE(g_ap3216c_channels),
    },
    {
        .name = ICM20608_NAME,
        .id = NO_DEVICE_ID,
        .status_mask = ICM20608_MASK,
        .channels = g_icm20608_channels,
        .channel_num = ARRAYSIZE(g_icm20608_channels),
        .control_channels = g_icm20608_control_channels,
        .control_channel_num = ARRAYSIZE(g_icm20608_control_channels),
    },
};

static int cmp_double_asc(const void *a, const void *b)
{
    double da = *(const double *)a;
    double db = *(const double *)b;

    if (da < db)
        return 1;
    if (da > db)
        return -1;
    return 0;
}

// 根据结构体表初始化所有 IIO 设备通道信息
void IIO_ScanDevices(unsigned int *status) {
    char path[256];
    char dev_path[256];
    char name[128];
    char buf[256];
    size_t info_num = ARRAYSIZE(iio_infos);

    size_t i;
    size_t n;

    ssize_t len;
    ssize_t total;

    int c;
    int k;
    int index;
    int count;
    int fd;

    const char *p;
    char *end;
    double *arr;
    double v;

    IIO_Channel_t *ch;
    IIO_Info_t *info;

    if (!iio_infos || info_num == 0)
        return;

    /* 1. 清理上一次的结果，保证可重复调用 */
    for (i = 0; i < info_num; i++) {
        for (c = 0; c < iio_infos[i].channel_num; c++) {
            ch = &iio_infos[i].channels[c];
            if (ch->avail_scales)
                free(ch->avail_scales);
            ch->avail_scales    = NULL;
            ch->avail_scale_num = 0;
        }
    }

    /* 2. 从 iio:device0 开始扫描，open 失败即结束 */
    for (index = 0; ; index++) {
        snprintf(path, sizeof(path), IIO_DEVICES_PATH_BASE "/iio:device%d/name", index);

        fd = open(path, O_RDONLY);
        if (fd < 0)
            break;                             /* 编号不连续，扫描结束 */

        len = read(fd, name, sizeof(name) - 1);
        close(fd);
        if (len <= 0)
            continue;
        
        name[len] = '\0';

        n = (size_t)len;
        while (n > 0 && (name[n - 1] == '\n' || name[n - 1] == '\r' || name[n - 1] == ' '  || name[n - 1] == '\t'))
            name[--n] = '\0';
        if (n == 0)
            continue;

        /* 3. 与 iio_infos 中的 name 匹配 */
        for (i = 0; i < info_num; i++) {
            info = &iio_infos[i];
            if (strcmp(name, info->name) != 0)
                continue;

            info->id = index;
            *status |= info->status_mask;

            snprintf(dev_path, sizeof(dev_path), IIO_DEVICES_PATH_BASE "/iio:device%d", index);

            /* 4. 遍历通道，读取 <scale_channel_name>_available */
            for (c = 0; c < info->channel_num; c++) {
                ch = &info->channels[c];
                if (!ch->scale_channel_name)
                    continue;

                snprintf(path, sizeof(path), "%s/%s_available", dev_path, ch->scale_channel_name);

                fd = open(path, O_RDONLY);
                if (fd < 0)
                    continue;                  /* 该通道没有 _available */

                total = read(fd, buf, sizeof(buf) - 1);
                close(fd);
                if (total <= 0)
                    continue;
                buf[total] = '\0';

                /* 4.1 先统计数值个数 */
                count = 0;
                p = buf;
                while (*p) {
                    while (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r')
                        p++;
                    if (!*p)
                        break;
                    // 判断是否是数值
                    strtod(p, &end);
                    if (end == p)
                        break;
                    count++;
                    p = end;
                }
                if (count <= 0)
                    continue;

                /* 分配连续数组 */
                arr = (double *)calloc((size_t)count, sizeof(double));
                if (!arr)
                    continue;

                /* 4.2 逐个解析填入连续数组 */
                k = 0;
                p = buf;
                while (*p && k < count) {
                    while (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r')
                        p++;
                    if (!*p)
                        break;
                    v = strtod(p, &end);
                    if (end == p)
                        break;
                    arr[k] = v;
                    k++;
                    p = end;
                }

                ch->avail_scales    = arr;
                ch->avail_scale_num = k;
                if (k > 1)
                    qsort(arr, (size_t)k, sizeof(double), cmp_double_asc);
                
                // for(uint32_t j = 0; j < k; j++){
                //     printf("Device %s, channel %s, available scale[%u] = %f\r\n", info->name, ch->scale_channel_name, j, arr[j]);
                // }

                // printf("g_ap3216c_channels: %x, channel addr: %x\r\n", g_ap3216c_channels, ch);
            }
            break;   /* 一个设备名只匹配一个条目 */
        }
    }
}

int IIO_OpenChannel(const char *device_name, const char *channel_name) {
    char path[256];
    size_t i;
    int c;
    int fd;
    size_t info_num = ARRAYSIZE(iio_infos);

    if (!iio_infos || !device_name || !channel_name)
        return -1;

    for (i = 0; i < info_num; i++) {
        IIO_Info_t *info = &iio_infos[i];
        if (strcmp(info->name, device_name) != 0)
            continue;

        /* 1. 查 channels 里的 input_channel_name / scale_channel_name */
        for (c = 0; c < info->channel_num; c++) {
            IIO_Channel_t *ch = &info->channels[c];

            if (ch->input_channel_name && strcmp(ch->input_channel_name, channel_name) == 0) {
                snprintf(path, sizeof(path), IIO_DEVICES_PATH_BASE "iio:device%d/%s", info->id, ch->input_channel_name);
                fd = open(path, O_RDONLY);
                return fd;
            }

            if (ch->scale_channel_name && strcmp(ch->scale_channel_name, channel_name) == 0) {
                snprintf(path, sizeof(path), IIO_DEVICES_PATH_BASE "iio:device%d/%s", info->id, ch->scale_channel_name);
                fd = open(path, ch->scale_channel_oflags);
                return fd;
            }
        }

        /* 2. 查 control_channels */
        for (c = 0; c < info->control_channel_num; c++) {
            IIO_Control_Channel_t *cc = &info->control_channels[c];
            if (!cc->name)
                continue;
            if (strcmp(cc->name, channel_name) != 0)
                continue;

            snprintf(path, sizeof(path), IIO_DEVICES_PATH_BASE "iio:device%d/%s", info->id, cc->name);
            fd = open(path, cc->oflags);
            return fd;
        }

        return -1;   /* 设备找到了但属性名没找到 */
    }

    return -2;       /* 设备没找到 */
}

int IIO_ReadChannel_double(int fd, double *data){
    char buf[64];
    int ret;
    char *end;

    ret = read(fd, buf, sizeof(buf) - 1);
    if(ret <= 0)
        return ret;
    buf[ret] = '\0';
    *data = strtod(buf, &end);
    if(end == buf)
        return -1;  /* 解析失败 */

    return 0;
}

int IIO_ReadChannel_int(int fd, int *data){
    char buf[64];
    int ret;
    char *end;

    ret = read(fd, buf, sizeof(buf) - 1);
    if(ret <= 0)
        return ret;
    buf[ret] = '\0';
    *data = strtol(buf, &end, 10);
    if(end == buf)
        return -1;  /* 解析失败 */

    return 0;
}

int IIO_WriteChannel(int fd, double value)
{
    char buf[256] = {0};
    ssize_t ret;

    if (fd < 0)
        return -1;

    snprintf(buf, sizeof(buf), "%.9f", value);

    ret = write(fd, buf, strlen(buf)+1);
    if (ret < 0){
        snprintf(buf, sizeof(buf), "%lld", (uint64_t)value);
        ret = write(fd, buf, strlen(buf)+1);
        if(ret < 0){
            return ret;
        }
    }

    return 0;
}

int IIO_GetIdByName(const char *name) {
    size_t i;
    size_t info_num = ARRAYSIZE(iio_infos);

    if (!iio_infos || !name)
        return -1;

    for (i = 0; i < info_num; i++) {
        if (iio_infos[i].name == NULL)
            continue;
        if (strcmp(iio_infos[i].name, name) == 0)
            return (int)iio_infos[i].id;
    }

    return -1;
}
IIO_Channel_t *IIO_GetCommonChannel_ByName(const char *device_name, const char *channel_name)
{
    size_t i;
    int c;
    IIO_Info_t *info;
    IIO_Channel_t *ch;
    size_t info_num = ARRAYSIZE(iio_infos);

    if (!iio_infos || !device_name || !channel_name)
        return NULL;

    for (i = 0; i < info_num; i++) {
        info = &iio_infos[i];
        if (!info->name || strcmp(info->name, device_name) != 0)
            continue;

        for (c = 0; c < info->channel_num; c++) {
            ch = &info->channels[c];

            if (ch->input_channel_name && strcmp(ch->input_channel_name, channel_name) == 0)
                return ch;

            if (ch->scale_channel_name && strcmp(ch->scale_channel_name, channel_name) == 0)
                return ch;
        }
        return NULL;   /* 设备找到但通道没找到 */
    }

    return NULL;       /* 设备没找到 */
}

IIO_Control_Channel_t *IIO_GetControlChannel_ByName(const char *device_name, const char *control_channel_name) {
    size_t i;
    int c;
    IIO_Info_t *info;
    IIO_Control_Channel_t *cc;
    size_t info_num = ARRAYSIZE(iio_infos);

    if (!iio_infos || !device_name || !control_channel_name)
        return NULL;

    for (i = 0; i < info_num; i++) {
        info = &iio_infos[i];
        if (!info->name || strcmp(info->name, device_name) != 0)
            continue;

        for (c = 0; c < info->control_channel_num; c++) {
            cc = &info->control_channels[c];
            if (cc->name && strcmp(cc->name, control_channel_name) == 0)
                return cc;
        }
        return NULL;   /* 设备找到但控制通道没找到 */
    }

    return NULL;       /* 设备没找到 */
}