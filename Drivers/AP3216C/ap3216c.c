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
// #include <linux/iio/sysfs.h>

#define SYSTEM_MODE_REG     0x00
#define IR_ALS_PS_DATABASE  0x0A
#define ALS_CONFIG_REG   0x10
#define PS_CONFIG_REG    0x20 
#define READ_INTERVAL       150

typedef struct {
    struct regmap * regmap;
    unsigned int timestamp;
    int ir_int;
    int als_int, als_dec, als_range;
    int ps_int, ps_range;
    int ir_ret, als_ret, ps_ret;
    struct mutex lock;
    enum {PS_FAR = 0, PS_CLOSE} ps_status;
} AP3216C_Data_t;

static const int g_als_precision[4] = {315266, 78767, 19699, 4928};
static const int g_ps_range[4] = {1, 2, 4, 8};

static const int g_als_avail[][2] = {
    {0, 315266},
    {0, 78767},
    {0, 19699},
    {0, 4928},
};

static int AP3216C_ReadData(AP3216C_Data_t *ap3216c_data){
    int i, ret;
    unsigned int data[6] = {0};
    int ir, als, ps;
    unsigned int als_config=0, ps_config=0;
    u64 tmp;

    for(i = 0; i < 6; i++){
        ret = regmap_read(ap3216c_data->regmap, IR_ALS_PS_DATABASE + i, &data[i]);
        if(ret < 0)
            return ret;
    }

    ret = regmap_read(ap3216c_data->regmap, ALS_CONFIG_REG, &als_config);
    if(ret < 0)
        return ret;

    ret = regmap_read(ap3216c_data->regmap, PS_CONFIG_REG, &ps_config);
    if(ret < 0)
        return ret;

    ir = (data[0] & 0x80) ? -1 : ((data[1] << 2) | (data[0] & 0x03));
    als = (data[3] << 8) | data[2];
    ps = ((data[4] | data[5]) & 0x40) ? -1 : (((data[5] & 0x3F) << 4) | (data[4] & 0x0F));

    // ap3216c_data->als_int = ((u64)als * g_als_precision[(als_config & 0x30) >> 4]) / 1000000;
    // ap3216c_data->als_dec = ((u64)als * g_als_precision[(als_config & 0x30) >> 4]) % 1000000;
    tmp = (u64)als * g_als_precision[(als_config & 0x30) >> 4];
    ap3216c_data->als_range = g_als_precision[(als_config & 0x30) >> 4];
    ap3216c_data->als_int = div_u64_rem(tmp, 1000000, &ap3216c_data->als_dec);
    ap3216c_data->als_ret = IIO_VAL_INT_PLUS_MICRO;

    // printk("als: %d", als);

    if(ps >= 0){
        ap3216c_data->ps_int = (ps * g_ps_range[(ps_config & 0x0C) >> 2]);
        ap3216c_data->ps_status = data[5] >> 7;
        ap3216c_data->ps_range = g_ps_range[(ps_config & 0x0C) >> 2];
        ap3216c_data->ps_ret = IIO_VAL_INT;
    }

    if(ir >= 0){
        ap3216c_data->ir_int = ir;
        ap3216c_data->ir_ret = IIO_VAL_INT;
    }

    return 0;
}

static int AP3216C_ReadRaw(struct iio_dev *indio_dev, struct iio_chan_spec const *chan, int *val, int *val2, long mask){
    AP3216C_Data_t *ap3216c_data = iio_priv(indio_dev);
    int ret = 0;
    
    mutex_lock(&ap3216c_data->lock);
    if(ap3216c_data->timestamp + READ_INTERVAL < jiffies_to_msecs(jiffies) || 1){
        ret = AP3216C_ReadData(ap3216c_data);
        if(ret < 0){
            goto unlock;
        }

        ap3216c_data->timestamp = jiffies_to_msecs(jiffies);
    }

    switch(chan->type){
        case IIO_INTENSITY:{
            switch(chan->channel2) {
                case IIO_MOD_LIGHT_CLEAR:{
                    switch(mask){
                        case IIO_CHAN_INFO_PROCESSED: {
                            *val = ap3216c_data->als_int;
                            *val2 = ap3216c_data->als_dec;
                            ret = ap3216c_data->als_ret;
                            goto unlock;
                        }
                        case IIO_CHAN_INFO_SCALE: {
                            *val = 0;
                            *val2 = ap3216c_data->als_range;
                            ret = IIO_VAL_INT_PLUS_MICRO;
                            goto unlock;
                        }
                        default:{
                            ret = -EINVAL;
                            goto unlock;
                        }
                    }
                }
                case IIO_MOD_LIGHT_IR:{
                    *val = ap3216c_data->ir_int;
                    ret = ap3216c_data->ir_ret;
                    goto unlock;
                }
                
                default:{
                    ret = -EINVAL;
                    goto unlock;
                }
            }
        }
        case IIO_PROXIMITY: {
            switch(mask){
                case IIO_CHAN_INFO_PROCESSED: {
                    *val = ap3216c_data->ps_int;
                    ret = ap3216c_data->ps_ret;
                    goto unlock;
                }
                case IIO_CHAN_INFO_SCALE: {
                    *val = ap3216c_data->ps_range;
                    ret = IIO_VAL_INT;
                    goto unlock;
                }
                default:{
                    ret = -EINVAL;
                    goto unlock;
                }
            }
        }
        default:{
            ret = -EINVAL;
            goto unlock;
        }

    }

unlock:
    mutex_unlock(&ap3216c_data->lock);
    return ret;
}

static int AP3216C_ReadAvail(struct iio_dev *indio_dev, struct iio_chan_spec const *chan, const int **vals, int *type, int *length, long mask) {
    switch (mask) {
        case IIO_CHAN_INFO_SCALE:{
            switch (chan->type) {
                case IIO_INTENSITY:{
                    switch(chan->channel2){
                        case IIO_MOD_LIGHT_CLEAR:{
                            *vals = (const int *)g_als_avail;   /* 4 个 int，nano 单位 */
                            *type = IIO_VAL_INT_PLUS_MICRO;
                            *length = ARRAY_SIZE(g_als_avail) * 2;  /* 每个值 2 个 int：整数 + 小数 */
                            return IIO_AVAIL_LIST;
                        }
                        default:
                            return -EINVAL;
                    }
                }
                    
                case IIO_PROXIMITY:{
                    *vals = (const int *)g_ps_range;
                    *type = IIO_VAL_INT;
                    *length = ARRAY_SIZE(g_ps_range);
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


static int AP3216C_ALSConfRange(AP3216C_Data_t *ap3216c_data, int val){
    int ret = 0;
    unsigned int als_config = 0;

    if(val > 3 || val < 0)
        return -EINVAL;

    ret = regmap_read(ap3216c_data->regmap, ALS_CONFIG_REG, &als_config);
    if(ret < 0)
        return ret;

    als_config &= ~0x30;
    als_config |= val << 4;

    ret = regmap_write(ap3216c_data->regmap, ALS_CONFIG_REG, als_config);
    if(ret < 0)
        return ret;

    return 0;
}

static int AP3216C_PSConfRange(AP3216C_Data_t *ap3216c_data, int val){
    int ret = 0;
    unsigned int ps_config = 0;

    if(val > 3 || val < 0)
        return -EINVAL;

    ret = regmap_read(ap3216c_data->regmap, PS_CONFIG_REG, &ps_config);
    if(ret < 0)
        return ret;

    ps_config &= ~0x0C;
    ps_config |= val << 2;

    ret = regmap_write(ap3216c_data->regmap, PS_CONFIG_REG, ps_config);
    if(ret < 0)
        return ret;

    return 0;
}

static int AP3216C_WriteRaw(struct iio_dev *indio_dev, struct iio_chan_spec const *chan, int val, int val2, long mask){
    AP3216C_Data_t *ap3216c_data = iio_priv(indio_dev);
    int ret = 0;

    mutex_lock(&ap3216c_data->lock);

    switch(chan->type){
        case IIO_INTENSITY:{
            switch(chan->channel2) {
                case IIO_MOD_LIGHT_CLEAR:{
                    switch(mask){
                        case IIO_CHAN_INFO_SCALE: {
                            if(val == 0 && val2 == 315266)
                                ret = AP3216C_ALSConfRange(ap3216c_data, 0);
                            else if(val == 0 && val2 == 78767)
                                ret = AP3216C_ALSConfRange(ap3216c_data, 1);
                            else if(val == 0 && val2 == 19699)
                                ret = AP3216C_ALSConfRange(ap3216c_data, 2);
                            else if(val == 0 && val2 == 4928)
                                ret = AP3216C_ALSConfRange(ap3216c_data, 3);
                            else 
                                ret = -EINVAL;
                            goto unlock;
                        }
                        default:{
                            ret = -EINVAL;
                            goto unlock;
                        }
                    }
                }
                default:{
                    ret = -EINVAL;
                    goto unlock;
                }
            }
        }
        case IIO_PROXIMITY: {
            switch(mask){
                case IIO_CHAN_INFO_SCALE: {
                    if(val == 1)
                        ret = AP3216C_PSConfRange(ap3216c_data, 0);
                    else if(val == 2)
                        ret = AP3216C_PSConfRange(ap3216c_data, 1);
                    else if(val == 4)
                        ret = AP3216C_PSConfRange(ap3216c_data, 2);
                    else if(val == 8)
                        ret = AP3216C_PSConfRange(ap3216c_data, 3);
                    else 
                        ret = -EINVAL;
                    goto unlock;
                }
                default:{
                    ret = -EINVAL;
                    goto unlock;
                }
            }
        }
        default:{
            ret = -EINVAL;
            goto unlock;
        }
    }

unlock:
    mutex_unlock(&ap3216c_data->lock);
    return ret;
}

static int AP3216C_WriteRaw_GetFmt(struct iio_dev *indio_dev, struct iio_chan_spec const *chan, long mask){
    switch (mask) {
        case IIO_CHAN_INFO_SCALE:{
            switch (chan->type) {
                case IIO_INTENSITY:{
                    switch(chan->channel2){
                        case IIO_MOD_LIGHT_CLEAR:
                            return IIO_VAL_INT_PLUS_MICRO;
                        default:
                            return -EINVAL;
                    }
                }
                    
                case IIO_PROXIMITY:
                    return IIO_VAL_INT;
                default:
                    return -EINVAL;
            }
        }
        default:
            return -EINVAL;
    }
}

static struct iio_info indio_info = {
    .read_raw = AP3216C_ReadRaw,
    .write_raw = AP3216C_WriteRaw,
    .write_raw_get_fmt = AP3216C_WriteRaw_GetFmt,
    .read_avail = AP3216C_ReadAvail
};

static struct iio_chan_spec indio_channels[] = {
    {
        .type = IIO_INTENSITY,
        .modified = 1,
        .channel2 = IIO_MOD_LIGHT_CLEAR,
        .address = 0x0C,
        .info_mask_separate = BIT(IIO_CHAN_INFO_PROCESSED) | BIT(IIO_CHAN_INFO_SCALE),
        .info_mask_separate_available = BIT(IIO_CHAN_INFO_SCALE),
    },
    {
        .type = IIO_INTENSITY,
        .modified = 1,
        .channel2 = IIO_MOD_LIGHT_IR,
        .address = 0x0A,
        .info_mask_separate = BIT(IIO_CHAN_INFO_PROCESSED),
    },
    {
        .type = IIO_PROXIMITY,
        .address = 0x0E,
        .info_mask_separate = BIT(IIO_CHAN_INFO_PROCESSED) | BIT(IIO_CHAN_INFO_SCALE),
        .info_mask_separate_available = BIT(IIO_CHAN_INFO_SCALE),
    },
};

static const struct regmap_config regmap_conf = {
    .name = "regmap_i2c_lqf",
    .reg_bits = 8,
    .val_bits = 8
};

static int AP3216C_Probe(struct i2c_client *client){
    int ret = -1;
    unsigned int val;
    AP3216C_Data_t *ap3216c_data;
    struct iio_dev *ap3216c_indio_dev;

    ap3216c_indio_dev = devm_iio_device_alloc(&client->dev, sizeof(*ap3216c_data));
    if (!ap3216c_indio_dev) {
        ret = -ENOMEM;
        goto fail_init;
    }

    ap3216c_data = iio_priv(ap3216c_indio_dev);
    if (!ap3216c_data) {
        ret = -ENOMEM;
        goto fail_init;
    }

    ap3216c_data->regmap = devm_regmap_init_i2c(client, &regmap_conf);
    if (IS_ERR(ap3216c_data->regmap)) {
        ret = PTR_ERR(ap3216c_data->regmap);
        goto fail_init;
    }

    mutex_init(&ap3216c_data->lock);

    ret = regmap_write(ap3216c_data->regmap, SYSTEM_MODE_REG, 0x04);
    if(ret < 0) {
        goto fail_init;
    }

    msleep(20);

    ret = regmap_write(ap3216c_data->regmap, SYSTEM_MODE_REG, 0x03);
    if(ret < 0) {
        goto fail_init;
    }

    udelay(1000);

    ret = regmap_read(ap3216c_data->regmap, SYSTEM_MODE_REG, &val);
    if(ret < 0) {
        goto fail_init;
    }
    if(val != 0x03){
        printk("rw err!!!\r\n");
        ret = -EINVAL;
        goto fail_init;
    }

    ap3216c_data->timestamp = jiffies_to_msecs(jiffies);

    ap3216c_indio_dev->name         = "AP3216C-lqf";
    ap3216c_indio_dev->dev.parent   = &client->dev;
    ap3216c_indio_dev->modes        = INDIO_DIRECT_MODE;
    ap3216c_indio_dev->info         = &indio_info;
    ap3216c_indio_dev->channels     = indio_channels;
    ap3216c_indio_dev->num_channels = ARRAY_SIZE(indio_channels);

    ret = devm_iio_device_register(&client->dev, ap3216c_indio_dev);
    if(ret < 0){
        goto fail_init;
    }

    return 0;
    
fail_init:
    return ret;
}


static void AP3216C_Remove(struct i2c_client *client){

}

/*******************************************************************************************/

static struct i2c_device_id Old_IdTable[] = {
    { "lqf,ap3216c", 0 },
    { /* Sentinel */ }
};

static struct of_device_id	MatchTable[] = {
    { .compatible = "lqf,ap3216c" },
    { /* Sentinel */ }
};

static struct i2c_driver AP3216C_Driver = {
    .driver = {
        .name = "ap3216c",
        .owner = THIS_MODULE,
        .of_match_table = of_match_ptr(MatchTable),
    },
    .id_table = Old_IdTable,
    .probe = AP3216C_Probe,
    .remove = AP3216C_Remove
};

// static struct platform_driver * const drivers[] = {
// 	&DTH11_Driver
// };

// 设备注册函数
static int __init MulChrdev_Init(void){
    return i2c_add_driver(&AP3216C_Driver);
}

static void __exit MulChrdev_Exit(void){
    i2c_del_driver(&AP3216C_Driver);
}

module_init(MulChrdev_Init);
module_exit(MulChrdev_Exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("lqf");
MODULE_DEVICE_TABLE(of, MatchTable);
MODULE_DESCRIPTION("AP3216C Driver");