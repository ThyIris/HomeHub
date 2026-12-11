#include <linux/module.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <linux/uaccess.h>
#include <linux/device.h>
#include <linux/io.h>
#include <linux/of.h>
#include <linux/gpio/consumer.h>
#include <linux/of_irq.h>
#include <linux/timer.h>
#include <linux/ioctl.h>
#include <linux/input.h>
#include <linux/interrupt.h>
#include <linux/platform_device.h>
#include <linux/i2c.h>
#include <linux/spi/spi.h>
#include <linux/regmap.h>
#include <linux/iio/iio.h>
#include <linux/completion.h>
#include <linux/timekeeping.h>
#include <linux/mutex.h>
#include <linux/iio/trigger.h>
#include <linux/iio/triggered_buffer.h>
#include <linux/iio/trigger_consumer.h>
#include <linux/iio/events.h>
#include <linux/math64.h>
// #include <linux/iio/sysfs.h>

/* ICM20608寄存器 
 *复位后所有寄存器地址都为0，除了
 *Register 107(0X6B) Power Management 1 	= 0x40
 *Register 117(0X75) WHO_AM_I 				= 0xAF或0xAE
 */
/* 陀螺仪和加速度自测(出产时设置，用于与用户的自检输出值比较） */
#define	ICM20_SELF_TEST_X_GYRO		0x00
#define	ICM20_SELF_TEST_Y_GYRO		0x01
#define	ICM20_SELF_TEST_Z_GYRO		0x02
#define	ICM20_SELF_TEST_X_ACCEL		0x0D
#define	ICM20_SELF_TEST_Y_ACCEL		0x0E
#define	ICM20_SELF_TEST_Z_ACCEL		0x0F

/* 陀螺仪静态偏移 */
#define	ICM20_XG_OFFS_USRH			0x13
#define	ICM20_XG_OFFS_USRL			0x14
#define	ICM20_YG_OFFS_USRH			0x15
#define	ICM20_YG_OFFS_USRL			0x16
#define	ICM20_ZG_OFFS_USRH			0x17
#define	ICM20_ZG_OFFS_USRL			0x18

#define	ICM20_SMPLRT_DIV			0x19
#define	ICM20_CONFIG				0x1A
#define	ICM20_GYRO_CONFIG			0x1B
#define	ICM20_ACCEL_CONFIG			0x1C
#define	ICM20_ACCEL_CONFIG2			0x1D
#define	ICM20_LP_MODE_CFG			0x1E
#define	ICM20_ACCEL_WOM_THR			0x1F
#define	ICM20_FIFO_EN				0x23
#define	ICM20_FSYNC_INT				0x36
#define	ICM20_INT_PIN_CFG			0x37
#define	ICM20_INT_ENABLE			0x38
#define	ICM20_INT_STATUS			0x3A

/* 加速度输出 */
#define	ICM20_ACCEL_XOUT_H			0x3B
#define	ICM20_ACCEL_XOUT_L			0x3C
#define	ICM20_ACCEL_YOUT_H			0x3D
#define	ICM20_ACCEL_YOUT_L			0x3E
#define	ICM20_ACCEL_ZOUT_H			0x3F
#define	ICM20_ACCEL_ZOUT_L			0x40

/* 温度输出 */
#define	ICM20_TEMP_OUT_H			0x41
#define	ICM20_TEMP_OUT_L			0x42

/* 陀螺仪输出 */
#define	ICM20_GYRO_XOUT_H			0x43
#define	ICM20_GYRO_XOUT_L			0x44
#define	ICM20_GYRO_YOUT_H			0x45
#define	ICM20_GYRO_YOUT_L			0x46
#define	ICM20_GYRO_ZOUT_H			0x47
#define	ICM20_GYRO_ZOUT_L			0x48

#define	ICM20_SIGNAL_PATH_RESET		0x68
#define	ICM20_ACCEL_INTEL_CTRL 		0x69
#define	ICM20_USER_CTRL				0x6A
#define	ICM20_PWR_MGMT_1			0x6B
#define	ICM20_PWR_MGMT_2			0x6C
#define	ICM20_FIFO_COUNTH			0x72
#define	ICM20_FIFO_COUNTL			0x73
#define	ICM20_FIFO_R_W				0x74
#define	ICM20_WHO_AM_I 				0x75

/* 加速度静态偏移 */
#define	ICM20_XA_OFFSET_H			0x77
#define	ICM20_XA_OFFSET_L			0x78
#define	ICM20_YA_OFFSET_H			0x7A
#define	ICM20_YA_OFFSET_L			0x7B
#define	ICM20_ZA_OFFSET_H			0x7D
#define	ICM20_ZA_OFFSET_L 			0x7E

#define DEFAULT_FREQ_US             5000
#define ICM20608_TEMP_PRECISIONx10  3268

#define ICM20608_INDIO_CHAN(_type, _channel2, _address, _scan_index)    \
    {   \
        .type = _type,  \
        .modified = 1,  \
        .channel2 = _channel2,  \
        .address = _address,    \
        .info_mask_separate = BIT(IIO_CHAN_INFO_PROCESSED),   \
        .info_mask_shared_by_type = BIT(IIO_CHAN_INFO_SCALE),   \
        .info_mask_shared_by_type_available = BIT(IIO_CHAN_INFO_SCALE), \
        .info_mask_shared_by_all = BIT(IIO_CHAN_INFO_SAMP_FREQ), \
        .scan_index = _scan_index,  \
        .scan_type = {  \
            .sign = 's',    \
            .realbits = 16, \
            .storagebits = 16,  \
            .shift = 0,     \
            .endianness = IIO_BE    \
        }   \
    }

typedef struct {
    struct regmap * regmap;
    struct mutex lock;
    struct timer_list timer;
    struct iio_trigger *indio_trig;
    bool trigger_status;
    unsigned long freq_us;
    struct {
        int16_t raw_data[7];
        aligned_s64 timestamp;
    } scan;
} ICM20608_Data_t;

static const int g_Accel_Range[4] = {2, 4, 8, 16};
static const int g_Accel_precision[4] = {598559, 1197119, 2394238, 4788476};  // IIO_VAL_INT_PLUS_NANO
static const int g_Accel_avail[][2] = {
    {0, 598559},
    {0, 1197119},
    {0, 2394238},
    {0, 4788476},
};

static const int g_Gyro_Range[4] = {250, 500, 1000, 2000};
static const int g_Gyro_precision[4] = {133160, 266320, 532640, 1065280};  // IIO_VAL_INT_PLUS_NANO
static const int g_Gyro_avail[][2] = {
    {0, 133160},
    {0, 266320},
    {0, 532640},
    {0, 1065280},
};

static int ICM20608_Init(struct regmap *map){
    unsigned int value = 0;
    int ret;

    ret = regmap_write(map, ICM20_PWR_MGMT_1, 0x80);
    if(ret < 0)
        return ret;
    
    mdelay(50);

    ret = regmap_write(map, ICM20_PWR_MGMT_1, 0x01);
    if(ret < 0)
        return ret;

    mdelay(50);

    // ret = regmap_read(map, ICM20_PWR_MGMT_1, &value);
    // if(ret < 0)
    //     return ret;

    // printk("ICM20608 ID = %#X\r\n", value);

    ret = regmap_read(map, ICM20_WHO_AM_I, &value);
    if(ret < 0)
        return ret;
        
    if (value != 0xAF && value != 0xAE) {
        printk("ICM20608 WHO_AM_I mismatch: %#X\n", value);
        return -ENODEV;
    }
    // printk("ICM20608 ID = %#X\r\n", value);

    ret = regmap_write(map, ICM20_SMPLRT_DIV, 0x00); 
    if(ret < 0)
        return ret;

    ret = regmap_write(map, ICM20_GYRO_CONFIG, 0x18); 
    if(ret < 0)
        return ret;

    ret = regmap_write(map, ICM20_ACCEL_CONFIG, 0x18); 
    if(ret < 0)
        return ret;

    ret = regmap_write(map, ICM20_CONFIG, 0x04); 
    if(ret < 0)
        return ret;

    ret = regmap_write(map, ICM20_ACCEL_CONFIG2, 0x04);
    if(ret < 0)
        return ret;

    ret = regmap_write(map, ICM20_PWR_MGMT_2, 0x00); 
    if(ret < 0)
        return ret;

    ret = regmap_write(map, ICM20_LP_MODE_CFG, 0x00); 
    if(ret < 0)
        return ret;

    ret = regmap_write(map, ICM20_FIFO_EN, 0x00); 
    if(ret < 0)
        return ret;

    ret = regmap_write(map, ICM20_INT_ENABLE, 0xE0); 
    if(ret < 0)
        return ret;

    ret = regmap_write(map, ICM20_ACCEL_WOM_THR, 0x20); 
    if(ret < 0)
        return ret;
        
    ret = regmap_write(map, ICM20_ACCEL_INTEL_CTRL, 0xC0); 
    if(ret < 0)
        return ret;

    return 0;
}

static int ICM20608_ReadData(ICM20608_Data_t *icm20608_data){
    unsigned char data[14] = {0};
    int ret;
    ret = regmap_bulk_read(icm20608_data->regmap, ICM20_ACCEL_XOUT_H, data, 14);
    if(ret < 0){
        return ret;
    }
    icm20608_data->scan.raw_data[0] = (signed short)((data[0] << 8) | data[1]);
    icm20608_data->scan.raw_data[1] = (signed short)((data[2] << 8) | data[3]);
    icm20608_data->scan.raw_data[2] = (signed short)((data[4] << 8) | data[5]);
    icm20608_data->scan.raw_data[3] = (signed short)((data[8] << 8) | data[9]);
    icm20608_data->scan.raw_data[4] = (signed short)((data[10] << 8) | data[11]);
    icm20608_data->scan.raw_data[5] = (signed short)((data[12] << 8) | data[13]);
    icm20608_data->scan.raw_data[6] = (signed short)((data[6] << 8) | data[7]);

    return 0;
}

static int ICM20608_ReadData_s16(ICM20608_Data_t *icm20608_data, uint8_t addr, signed short *val){
    unsigned char data[2] = {0};
    int ret;

    ret = regmap_bulk_read(icm20608_data->regmap, addr, data, sizeof(data));
    if(ret < 0){
        return ret;
    }

    *val = (signed short)((data[0] << 8) | data[1]);

    return 0;
}

static int ICM20608_ReadAccelScale(ICM20608_Data_t *icm20608_data){
    unsigned int range;
    int ret;

    ret = regmap_read(icm20608_data->regmap, ICM20_ACCEL_CONFIG, &range);
    if(ret < 0){
        return ret;
    }

    range = (range >> 3) & 0x03;

    return range;
}

static int ICM20608_ReadGyroScale(ICM20608_Data_t *icm20608_data){
    unsigned int range;
    int ret;

    ret = regmap_read(icm20608_data->regmap, ICM20_GYRO_CONFIG, &range);
    if(ret < 0){
        return ret;
    }

    range = (range >> 3) & 0x03;

    return range;
}

static int ICM20608_ParseData(ICM20608_Data_t *icm20608_data, uint8_t addr, int *val, int *val2){
    unsigned char data[2] = {0};
    int range_index;
    signed short sample_data;
    int ret;
    s64 tmp;
    
    if(addr >= ICM20_ACCEL_XOUT_H && addr <= ICM20_ACCEL_ZOUT_L){
        ret = regmap_bulk_read(icm20608_data->regmap, addr, data, sizeof(data));
        if(ret < 0){
            return ret;
        }

        sample_data = (signed short)((data[0] << 8) | data[1]);
        // printk("raw_data: %d\r\n", sample_data);

        range_index = ICM20608_ReadAccelScale(icm20608_data);
        if(range_index < 0)
            return range_index;
        
        tmp = (s64)sample_data * g_Accel_precision[range_index];
        // printk("precision: %d\r\n", g_Accel_precision[range_index]);
        *val = div_s64_rem(tmp, 1000000000, val2);

        return IIO_VAL_INT_PLUS_NANO;
    }
    else if(addr >= ICM20_GYRO_XOUT_H && addr <= ICM20_GYRO_ZOUT_L){
        ret = regmap_bulk_read(icm20608_data->regmap, addr, data, sizeof(data));
        if(ret < 0){
            return ret;
        }

        sample_data = (signed short)((data[0] << 8) | data[1]);

        range_index = ICM20608_ReadGyroScale(icm20608_data);
        if(range_index < 0)
            return range_index;
        
        tmp = (s64)sample_data * g_Gyro_precision[range_index];
        *val = div_s64_rem(tmp, 1000000000, val2);

        return IIO_VAL_INT_PLUS_NANO;
    }
    else if(addr == ICM20_TEMP_OUT_H){
        ret = regmap_bulk_read(icm20608_data->regmap, addr, data, sizeof(data));
        if(ret < 0){
            return ret;
        }

        sample_data = (signed short)((data[0] << 8) | data[1]);
        
        tmp = div_s64((s64)sample_data * 1000000 * 10, ICM20608_TEMP_PRECISIONx10) + 25 * 1000000;
        *val = div_s64_rem(tmp, 1000000, val2);

        return IIO_VAL_INT_PLUS_MICRO;
    }

    return -EINVAL;
}

static int ICM20608_ReadRaw(struct iio_dev *indio_dev, struct iio_chan_spec const *chan, int *val, int *val2, long mask){
    ICM20608_Data_t *icm20608_data = iio_priv(indio_dev);
    int ret = 0;
    
    mutex_lock(&icm20608_data->lock);

    switch(mask){
        case IIO_CHAN_INFO_PROCESSED:{
            ret = ICM20608_ParseData(icm20608_data, chan->address, val, val2);
            goto unlock;
        }
        case IIO_CHAN_INFO_SCALE:{
            switch(chan->type){
                case IIO_ACCEL:{
                    ret = ICM20608_ReadAccelScale(icm20608_data);
                    if(ret < 0)
                        goto unlock;
                    *val = 0;
                    *val2 = g_Accel_precision[ret];
                    ret = IIO_VAL_INT_PLUS_NANO;
                    goto unlock;
                }
                case IIO_ANGL_VEL:{
                    ret = ICM20608_ReadGyroScale(icm20608_data);
                    if(ret < 0)
                        goto unlock;
                    *val = 0;
                    *val2 = g_Gyro_precision[ret];
                    ret = IIO_VAL_INT_PLUS_NANO;
                    goto unlock;
                }
                case IIO_TEMP:{
                    *val = 0;
                    *val2 = 1000000 * 10 / ICM20608_TEMP_PRECISIONx10;
                    ret = IIO_VAL_INT_PLUS_MICRO;
                    goto unlock;
                }
                default:{
                    ret = -EINVAL;
                    goto unlock;
                }
            }
        }
        case IIO_CHAN_INFO_SAMP_FREQ:{
            *val = 1000000 / icm20608_data->freq_us;
            ret = IIO_VAL_INT;
            goto unlock;
        }
        default:{
            ret = -EINVAL;
            goto unlock;
        }
    }

unlock:
    mutex_unlock(&icm20608_data->lock);
    return ret;
}

static int ICM20608_ReadAvail(struct iio_dev *indio_dev, struct iio_chan_spec const *chan, const int **vals, int *type, int *length, long mask) {
    switch (mask) {
        case IIO_CHAN_INFO_SCALE:{
            switch (chan->type) {
                case IIO_ACCEL:{
                    *vals = (const int *)g_Accel_avail;   /* 4 个 int，nano 单位 */
                    *type = IIO_VAL_INT_PLUS_NANO;
                    *length = ARRAY_SIZE(g_Accel_avail) * 2;  /* 每个值 2 个 int：整数 + 小数 */
                    return IIO_AVAIL_LIST;
                }
                case IIO_ANGL_VEL:{
                    *vals = (const int *)g_Gyro_avail;
                    *type = IIO_VAL_INT_PLUS_NANO;
                    *length = ARRAY_SIZE(g_Gyro_avail) * 2;
                    return IIO_AVAIL_LIST;
                }
                default:
                    return -EINVAL;
            }
        }
        default:
            return -EINVAL;
    }
}

static int ICM20608_WriteRaw(struct iio_dev *indio_dev, struct iio_chan_spec const *chan, int val, int val2, long mask){
    ICM20608_Data_t *icm20608_data = iio_priv(indio_dev);
    unsigned int range;
    int i, ret = 0;
    
    mutex_lock(&icm20608_data->lock);

    switch(mask){
        case IIO_CHAN_INFO_SCALE:{
            switch(chan->type){
                case IIO_ACCEL:{
                    ret = regmap_read(icm20608_data->regmap, ICM20_ACCEL_CONFIG, &range);
                    if(ret < 0)
                        goto unlock;

                    range &= ~0x18;

                    for(i = 0; i < ARRAY_SIZE(g_Accel_precision); i++){
                        if(val == 0 && val2 == g_Accel_precision[i])
                            break;
                    }

                    if(i >= ARRAY_SIZE(g_Accel_precision)){
                        ret = -EINVAL;
                        goto unlock;
                    }

                    range |= (i << 3);

                    ret = regmap_write(icm20608_data->regmap, ICM20_ACCEL_CONFIG, range);
                    if(ret < 0)
                        goto unlock;

                    goto unlock;
                }
                case IIO_ANGL_VEL:{
                    ret = regmap_read(icm20608_data->regmap, ICM20_GYRO_CONFIG, &range);
                    if(ret < 0)
                        goto unlock;

                    range &= ~0x18;

                    for(i = 0; i < ARRAY_SIZE(g_Gyro_precision); i++){
                        if(val == 0 && val2 == g_Gyro_precision[i])
                            break;
                    }

                    if(i >= ARRAY_SIZE(g_Gyro_precision)){
                        ret = -EINVAL;
                        goto unlock;
                    }

                    range |= (i << 3);
                    
                    ret = regmap_write(icm20608_data->regmap, ICM20_GYRO_CONFIG, range);
                    if(ret < 0)
                        goto unlock;

                    goto unlock;
                }
                default:{
                    ret = -EINVAL;
                    goto unlock;
                }
            }
        }
        case IIO_CHAN_INFO_SAMP_FREQ:{
            if (val < 1 || val > 100){
                ret = -EINVAL;
                goto unlock;
            }
            icm20608_data->freq_us = 1000000 / val;

            if(icm20608_data->trigger_status)
                mod_timer(&icm20608_data->timer, jiffies + usecs_to_jiffies(icm20608_data->freq_us));

            goto unlock;
        }
        default:{
            ret = -EINVAL;
            goto unlock;
        }
    }

unlock:
    mutex_unlock(&icm20608_data->lock);
    return ret;
}

static int ICM20608_WriteRaw_GetFmt(struct iio_dev *indio_dev, struct iio_chan_spec const *chan, long mask){
    switch(mask){
        case IIO_CHAN_INFO_SCALE:{
            switch(chan->type){
                case IIO_ACCEL:{
                    return IIO_VAL_INT_PLUS_NANO;
                }
                case IIO_ANGL_VEL:{
                    return IIO_VAL_INT_PLUS_NANO;
                }
                default:{
                    return -EINVAL;
                }
            }
        }
        case IIO_CHAN_INFO_SAMP_FREQ:{
            return IIO_VAL_INT;
        }
        default:{
            return -EINVAL;
        }
    }
}

static int ICM20608_Read_EventConfig(struct iio_dev *indio_dev, const struct iio_chan_spec *chan, enum iio_event_type type, enum iio_event_direction dir){
    int ret;
    unsigned int data;
    ICM20608_Data_t *icm20608_data = iio_priv(indio_dev);

    mutex_lock(&icm20608_data->lock);

    ret = regmap_read(icm20608_data->regmap, ICM20_INT_ENABLE, &data); 
    if(ret < 0){
        mutex_unlock(&icm20608_data->lock);
        return ret;
    }

    mutex_unlock(&icm20608_data->lock);
    return ((data & 0xE0) == 0xE0);
}

static int ICM20608_Write_EventConfig(struct iio_dev *indio_dev, const struct iio_chan_spec *chan, enum iio_event_type type, enum iio_event_direction dir, bool state){
    int ret;
    ICM20608_Data_t *icm20608_data = iio_priv(indio_dev);

    mutex_lock(&icm20608_data->lock);

    ret = regmap_write(icm20608_data->regmap, ICM20_INT_ENABLE, state ? 0xE0 : 0x00); 
    if(ret < 0){
        mutex_unlock(&icm20608_data->lock);
        return ret;
    }

    mutex_unlock(&icm20608_data->lock);
    return 0;
}

static int ICM20608_ReadEventValue(struct iio_dev *indio_dev, const struct iio_chan_spec *chan, enum iio_event_type type, enum iio_event_direction dir, enum iio_event_info info, int *val, int *val2){
    int ret;
    ICM20608_Data_t *icm20608_data = iio_priv(indio_dev);

    mutex_lock(&icm20608_data->lock);

    switch(info){
        case IIO_EV_INFO_VALUE:{
            ret = regmap_read(icm20608_data->regmap, ICM20_ACCEL_WOM_THR, val); 
            if(ret < 0)
                goto unlock;

            ret = IIO_VAL_INT;
            goto unlock;
        }
        default:{
            ret = -EINVAL;
            goto unlock;
        }
    }

unlock:
    mutex_unlock(&icm20608_data->lock);
    return ret;
}

static int ICM20608_WriteEventValue(struct iio_dev *indio_dev, const struct iio_chan_spec *chan, enum iio_event_type type, enum iio_event_direction dir, enum iio_event_info info, int val, int val2){
    int ret;
    ICM20608_Data_t *icm20608_data = iio_priv(indio_dev);

    mutex_lock(&icm20608_data->lock);

    switch(info){
        case IIO_EV_INFO_VALUE:{
            if(val > 255 || val < 0){
                ret = -EINVAL;
                goto unlock;
            }

            ret = regmap_write(icm20608_data->regmap, ICM20_ACCEL_WOM_THR, val); 
            if(ret < 0)
                goto unlock;

            goto unlock;
        }
        default:{
            ret = -EINVAL;
            goto unlock;
        }
    }

unlock:
    mutex_unlock(&icm20608_data->lock);
    return ret;
}

static struct iio_info indio_info = {
    .read_raw = ICM20608_ReadRaw,
    .read_avail = ICM20608_ReadAvail,
    .write_raw = ICM20608_WriteRaw,
    .write_raw_get_fmt = ICM20608_WriteRaw_GetFmt,
    .read_event_config = ICM20608_Read_EventConfig,
	.write_event_config = ICM20608_Write_EventConfig,
	.read_event_value = ICM20608_ReadEventValue,
	.write_event_value = ICM20608_WriteEventValue,
};

static const struct iio_event_spec icm20608_thresh_events[] = {
	{
		.type = IIO_EV_TYPE_THRESH,
		.dir = IIO_EV_DIR_RISING,
		.mask_separate = BIT(IIO_EV_INFO_ENABLE) | BIT(IIO_EV_INFO_VALUE)
	}
};

static struct iio_chan_spec indio_channels[] = {
    ICM20608_INDIO_CHAN(IIO_ACCEL, IIO_MOD_X, ICM20_ACCEL_XOUT_H, 0),
    ICM20608_INDIO_CHAN(IIO_ACCEL, IIO_MOD_Y, ICM20_ACCEL_YOUT_H, 1),
    ICM20608_INDIO_CHAN(IIO_ACCEL, IIO_MOD_Z, ICM20_ACCEL_ZOUT_H, 2),
    ICM20608_INDIO_CHAN(IIO_ANGL_VEL, IIO_MOD_X, ICM20_GYRO_XOUT_H, 3),
    ICM20608_INDIO_CHAN(IIO_ANGL_VEL, IIO_MOD_Y, ICM20_GYRO_YOUT_H, 4),
    ICM20608_INDIO_CHAN(IIO_ANGL_VEL, IIO_MOD_Z, ICM20_GYRO_ZOUT_H, 5),
    {   
        .type = IIO_TEMP,    
        .address = ICM20_TEMP_OUT_H,    
        .info_mask_separate = BIT(IIO_CHAN_INFO_PROCESSED) | BIT(IIO_CHAN_INFO_SCALE),    
        .scan_index = 6,  
        .scan_type = {  
            .sign = 's',    
            .realbits = 16, 
            .storagebits = 16,  
            .shift = 0,     
            .endianness = IIO_BE    
        }   
    },

    IIO_CHAN_SOFT_TIMESTAMP(7),   // 使能 scan_timestamp，让它能够在 iio_push_to_buffers_with_ts 一起发送时间戳

    {
		.type = IIO_ACCEL,
		.modified = 1,
		.channel2 = IIO_MOD_X_OR_Y_OR_Z,
		.scan_index = -1, /* Fake channel for axis OR'ing */
		.event_spec = icm20608_thresh_events,
		.num_event_specs = ARRAY_SIZE(icm20608_thresh_events),
	}
};

static int icm20608_set_trigger_state(struct iio_trigger *trig, bool state) {
	ICM20608_Data_t *icm20608_data = iio_trigger_get_drvdata(trig);

	icm20608_data->trigger_status = state;

    // printk("set_trigger_state: %d\n", state);

    if(icm20608_data->trigger_status)
        mod_timer(&icm20608_data->timer, jiffies + usecs_to_jiffies(icm20608_data->freq_us));
    else
        timer_delete_sync(&icm20608_data->timer);

    return 0;
}

static struct iio_trigger_ops icm20608_trigger_ops = {
    .set_trigger_state = icm20608_set_trigger_state
};

static const struct regmap_config regmap_conf = {
    .name = "regmap_spi_lqf",
    .reg_bits = 8,
    .val_bits = 8,
    .read_flag_mask = 0x80
};

static void icm20608_timer_handler(struct timer_list *t){
    unsigned long flags;
    ICM20608_Data_t *icm20608_data = container_of(t, ICM20608_Data_t, timer);

    if(icm20608_data->trigger_status){
        local_irq_save(flags);
        iio_trigger_poll(icm20608_data->indio_trig);
        local_irq_restore(flags);
        mod_timer(t, jiffies + usecs_to_jiffies(icm20608_data->freq_us));
    }
}


static irqreturn_t icm20608_trigger_handler(int irq, void *p){
    struct iio_poll_func *pf = p;
    struct iio_dev *icm20608_indio_dev = pf->indio_dev;
    ICM20608_Data_t *icm20608_data = iio_priv(icm20608_indio_dev);
    int bit, ret = 0, i = 0;
    signed short val;

    mutex_lock(&icm20608_data->lock);

    if (*(icm20608_indio_dev->active_scan_mask) == GENMASK(6, 0)) {
		ret = ICM20608_ReadData(icm20608_data);
		if (ret < 0) {
            mutex_unlock(&icm20608_data->lock);
            goto fail;
        }
	} else {
		iio_for_each_active_channel(icm20608_indio_dev, bit) {
			ret = ICM20608_ReadData_s16(icm20608_data, icm20608_indio_dev->channels[bit].address, &val);
			if (ret < 0) {
                mutex_unlock(&icm20608_data->lock);
                goto fail;
            }
			icm20608_data->scan.raw_data[i++] = val;
		}
	}

    mutex_unlock(&icm20608_data->lock);

    // printk("icm20608_indio_dev->scan_bytes = %d", icm20608_indio_dev->scan_bytes);

    // 用于通知用户空间 poll
	iio_push_to_buffers_with_ts(icm20608_indio_dev, &icm20608_data->scan, 
                        sizeof(icm20608_data->scan), pf->timestamp);

fail:
    // 用于释放 iio_trigger_poll 的触发器
    iio_trigger_notify_done(icm20608_indio_dev->trig);

    return IRQ_HANDLED;
}

static irqreturn_t ICM20608_IrqHandler(int irq, void *dev_id){
    unsigned int status;
    struct iio_dev *icm20608_indio_dev = (struct iio_dev *)dev_id;
    ICM20608_Data_t *icm20608_data = iio_priv(icm20608_indio_dev);
    s64 ts = iio_get_time_ns(icm20608_indio_dev);
    
    regmap_read(icm20608_data->regmap, ICM20_INT_STATUS, &status);  // 清除芯片中断标志位

    iio_push_event(icm20608_indio_dev,
                IIO_MOD_EVENT_CODE(IIO_ACCEL, 0, IIO_MOD_X_OR_Y_OR_Z, IIO_EV_TYPE_THRESH, IIO_EV_DIR_RISING),ts);

    // printk("INT_Test!!!\r\n");

    return IRQ_HANDLED;
}

static int ICM20608_Probe(struct spi_device *spi){
    int ret = -1;
    ICM20608_Data_t *icm20608_data;
    struct iio_dev *icm20608_indio_dev;

    icm20608_indio_dev = devm_iio_device_alloc(&spi->dev, sizeof(*icm20608_data));
    if (!icm20608_indio_dev) {
        ret = -ENOMEM;
        goto fail_init;
    }

    icm20608_data = iio_priv(icm20608_indio_dev);
    if (!icm20608_data) {
        ret = -ENOMEM;
        goto fail_init;
    }

    icm20608_data->freq_us = DEFAULT_FREQ_US;
    spi_set_drvdata(spi, icm20608_indio_dev);

    icm20608_data->regmap = devm_regmap_init_spi(spi, &regmap_conf);
    if (IS_ERR(icm20608_data->regmap)) {
        ret = PTR_ERR(icm20608_data->regmap);
        goto fail_init;
    }

    mutex_init(&icm20608_data->lock);

    ret = ICM20608_Init(icm20608_data->regmap);
    if(ret < 0)
        goto fail_init;

    icm20608_indio_dev->name         = "ICM20608-lqf";
    icm20608_indio_dev->dev.parent   = &spi->dev;
    icm20608_indio_dev->modes        = INDIO_DIRECT_MODE;
    icm20608_indio_dev->info         = &indio_info;
    icm20608_indio_dev->channels     = indio_channels;
    icm20608_indio_dev->num_channels = ARRAY_SIZE(indio_channels);

    timer_setup(&icm20608_data->timer, icm20608_timer_handler, 0);

    icm20608_data->indio_trig = devm_iio_trigger_alloc(&spi->dev, "icm20608_iio_trigger");
    if (!icm20608_data->indio_trig) {
        ret = -ENOMEM;
        goto fail_init;
    }

    iio_trigger_set_drvdata(icm20608_data->indio_trig, icm20608_data);

    icm20608_data->indio_trig->ops = &icm20608_trigger_ops;

    ret = devm_iio_trigger_register(&spi->dev, icm20608_data->indio_trig);
    if (ret) 
        goto fail_init;
    
    ret = devm_iio_triggered_buffer_setup(&spi->dev, icm20608_indio_dev, 
                iio_pollfunc_store_time, icm20608_trigger_handler, NULL);
    if (ret < 0) 
		goto fail_init;
    
    ret = iio_trigger_set_immutable(icm20608_indio_dev, icm20608_data->indio_trig);
    if (ret < 0)
        goto fail_init;

    if (spi->irq <= 0) {
        dev_err(&spi->dev, "no irq in device tree\n");
        ret = -EINVAL;
        goto fail_init;
    }

    ret = devm_request_threaded_irq(&spi->dev, spi->irq, NULL, ICM20608_IrqHandler, 
                            IRQF_TRIGGER_RISING | IRQF_ONESHOT, "icm20608-irq", icm20608_indio_dev);
    if (ret < 0) 
		goto fail_init;

    ret = devm_iio_device_register(&spi->dev, icm20608_indio_dev);
	if (ret < 0) 
		goto fail_init;

    return 0;
    
fail_init:
    return ret;
}


static void ICM20608_Remove(struct spi_device *spi){
    struct iio_dev *icm20608_indio_dev = spi_get_drvdata(spi);
    ICM20608_Data_t *icm20608_data = iio_priv(icm20608_indio_dev);

    timer_shutdown_sync(&icm20608_data->timer);

    // // 释放 iio_trigger_set_immutable() 增加的引用计数
    // iio_trigger_put(icm20608_data->indio_trig);
    // icm20608_indio_dev->trig = NULL;
}

/*******************************************************************************************/

static struct spi_device_id Old_IdTable[] = {
    { "lqf,icm20608", 0 },
    { "icm20608", 0 },
    { /* Sentinel */ }
};

static struct of_device_id	MatchTable[] = {
    { .compatible = "lqf,icm20608" },
    { /* Sentinel */ }
};

static struct spi_driver ICM20608_Driver = {
    .driver = {
        .name = "icm20608",
        .owner = THIS_MODULE,
        .of_match_table = of_match_ptr(MatchTable),
    },
    .id_table = Old_IdTable,
    .probe = ICM20608_Probe,
    .remove = ICM20608_Remove
};

// static struct platform_driver * const drivers[] = {
// 	&DTH11_Driver
// };

// 设备注册函数
static int __init MulChrdev_Init(void){
    return spi_register_driver(&ICM20608_Driver);
}

static void __exit MulChrdev_Exit(void){
    spi_unregister_driver(&ICM20608_Driver);
}

module_init(MulChrdev_Init);
module_exit(MulChrdev_Exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("lqf");
MODULE_DEVICE_TABLE(spi, Old_IdTable);
MODULE_DESCRIPTION("ICM20608 Driver");