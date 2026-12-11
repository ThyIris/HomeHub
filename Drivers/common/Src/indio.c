#include "indio.h"

#include "icm20608.h"

/*
 * icm20608陀螺仪分辨率，对应250、500、1000、2000，计算方法：
 * 以正负250度量程为例，500/2^16=0.007629，扩大1000000倍，就是7629
 */
static const int gyro_scale_icm20608[] = {7629, 15258, 30517, 61035};

/* 
 * icm20608加速度计分辨率，对应2、4、8、16 计算方法：
 * 以正负2g量程为例，4/2^16=0.000061035，扩大1000000000倍，就是61035
 */
static const int accel_scale_icm20608[] = {61035, 122070, 244140, 488281};

int Read_Scale_Val2(struct regmap *map, struct iio_chan_spec const *chan, int *val, int *val2){
    unsigned int value;
    switch(chan->type){
        case IIO_ACCEL:
            regmap_read(map, ICM20_ACCEL_CONFIG, &value);
            value = (value >> 3) & 0x03;
            *val = 0;
            *val2 = accel_scale_icm20608[value];
            return IIO_VAL_INT_PLUS_NANO;
        case IIO_ANGL_VEL:
            regmap_read(map, ICM20_GYRO_CONFIG, &value);
            value = (value >> 3) & 0x03;
            *val = 0;
            *val2 = gyro_scale_icm20608[value];
            return IIO_VAL_INT_PLUS_MICRO;
        case IIO_TEMP:
            *val = ICM20608_TEMP_SCALE / 1000000;
            *val2 = ICM20608_TEMP_SCALE % 1000000;
            return IIO_VAL_INT_PLUS_MICRO;

        default:
            return -EINVAL;
    }
}

int Write_Scale_Val2(struct regmap *map, struct iio_chan_spec const *chan, int val2){
    const int * scale_buf;
    unsigned int reg;
    int i, ret;

    switch(chan->type){
        case IIO_ACCEL:
            scale_buf = accel_scale_icm20608;
            reg = ICM20_ACCEL_CONFIG;
            break;
        case IIO_ANGL_VEL:
            scale_buf = gyro_scale_icm20608;
            reg = ICM20_GYRO_CONFIG;
            break;
        default:
            return -EINVAL;
    }

    for(i = 0; i < 4; i++){
        if(val2 == scale_buf[i]){
            ret = regmap_write(map, reg, i << 3);
            return ret;
        }
    }
    return -EINVAL;
}

int IIO_Read_Raw(struct iio_dev *indio_dev,
			    struct iio_chan_spec const *chan,
			    int *val,
			    int *val2,
			    long mask) {

    struct device_info * dev = iio_priv(indio_dev);
    __be16 val_u16;
    int ret;

    switch(mask){
        case IIO_CHAN_INFO_RAW:
            mutex_lock(&dev->lock);
            regmap_bulk_read(dev->regmap, chan->address, &val_u16, 2);
            mutex_unlock(&dev->lock);
            *val = (signed short)be16_to_cpup(&val_u16);
            return IIO_VAL_INT;
        case IIO_CHAN_INFO_SCALE:
            mutex_lock(&dev->lock);
			ret = Read_Scale_Val2(dev->regmap, chan, val, val2);
            mutex_unlock(&dev->lock);
            return ret;
        default:
            return -EINVAL;
    }
}

int IIO_Write_Raw(struct iio_dev *indio_dev,
                struct iio_chan_spec const *chan,
                int val,
                int val2,
                long mask) {

    struct device_info * dev = iio_priv(indio_dev);
    int ret;

    switch(mask){
        case IIO_CHAN_INFO_SCALE:
            mutex_lock(&dev->lock);
            ret = Write_Scale_Val2(dev->regmap, chan, val2);
            mutex_unlock(&dev->lock);
            break;
        default:
            ret = -EINVAL;
            break;
    }

    return ret;
}

int IIO_Write_Raw_Get_Fmt(struct iio_dev *indio_dev,
			 struct iio_chan_spec const *chan,
			 long mask) {
    
    switch(mask){
        case IIO_CHAN_INFO_SCALE:
            switch(chan->type){
                case IIO_ACCEL:
                    return IIO_VAL_INT_PLUS_NANO;
                case IIO_ANGL_VEL:
                    return IIO_VAL_INT_PLUS_MICRO;
                default:
                    return -EINVAL;
            }
        default:
            return -EINVAL;
    }
    

}

void IIO_Info_Init(struct iio_info *indio_info) {
    indio_info->driver_module       = THIS_MODULE;
    indio_info->read_raw            = IIO_Read_Raw;
    indio_info->write_raw           = IIO_Write_Raw;
    indio_info->write_raw_get_fmt   = IIO_Write_Raw_Get_Fmt;
}