#ifndef __IIO_RW_H
#define __IIO_RW_H

#define NO_DEVICE_ID    0xFFFFFFFFU

#include "hub.h"

typedef struct {
    char *input_channel_name;   // IIO 通道名
    char *scale_channel_name;   // IIO 通道名
    int scale_channel_oflags;   // IIO scale 通道打开标志
    double *avail_scales;   // 可选的 scale 值的数组
    unsigned int avail_scale_num; // 可选的 scale 值个数
} IIO_Channel_t;

typedef struct {
    char *name;   // IIO 通道名
    int oflags;   // IIO 通道打开标志
} IIO_Control_Channel_t;

typedef struct {
    char *name;     // IIO 设备名
    unsigned int id;     // IIO 号
    unsigned int status_mask;   // IIO 设备状态掩码
    IIO_Channel_t *channels;   // IIO 通道数组
    unsigned int channel_num;    // IIO 通道数
    IIO_Control_Channel_t *control_channels;   // IIO 控制通道数组
    unsigned int control_channel_num;    // IIO 控制通道数
} IIO_Info_t;

#ifdef __cplusplus
extern "C" {
#endif

void IIO_ScanDevices(unsigned int *status);
int IIO_OpenChannel(const char *device_name, const char *channel_name);
int IIO_ReadChannel_double(int fd, double *data);
int IIO_ReadChannel_int(int fd, int *data);
int IIO_WriteChannel(int fd, double value);
int IIO_GetIdByName(const char *name);
IIO_Channel_t *IIO_GetCommonChannel_ByName(const char *device_name, const char *channel_name);
IIO_Control_Channel_t *IIO_GetControlChannel_ByName(const char *device_name, const char *control_channel_name);

#ifdef __cplusplus
}
#endif

#endif