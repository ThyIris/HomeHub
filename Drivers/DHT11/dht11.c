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

#define DHT11_DATA_VALID_TIME	2000000000  /* 2s in ns */

#define DHT11_EDGES_PREAMBLE 2
#define DHT11_BITS_PER_READ 40
#define DHT11_EDGES_PER_READ (2 * DHT11_BITS_PER_READ + DHT11_EDGES_PREAMBLE + 1 - 1)

#define DHT11_START_TRANSMISSION_MIN	18000  /* us */
#define DHT11_START_TRANSMISSION_MAX	20000  /* us */
#define DHT11_MIN_TIMERES	20000  /* ns */
#define DHT11_THRESHOLD		49000  /* ns */

#define DTH11_INDIO_CHAN(_type)    \
{   \
    .type = _type,  \
    .info_mask_separate = BIT(IIO_CHAN_INFO_PROCESSED),   \
}

typedef struct {
    s64 timestamp;
    int irq;
    struct gpio_desc *data_gpiod;
    struct completion		completion;
    int				num_edges;
	struct {s64 ts; int value;} edges[DHT11_EDGES_PER_READ];
    enum {DTH11_WAIT=0, DTH11_START} status;
    struct mutex lock;
    int temp_int, temp_dec, hum_int, hum_dec;
} DTH11_Data_t;

static irqreturn_t DTH11_Handler(int irq, void *dev_id){
    DTH11_Data_t *dth11_data = (DTH11_Data_t *)dev_id;
    int gpio_value;

    gpio_value = gpiod_get_value(dth11_data->data_gpiod);
    if(dth11_data->status==DTH11_WAIT && gpio_value){
        dth11_data->status = DTH11_START;
    }
    else if(dth11_data->status == DTH11_START && dth11_data->num_edges < DHT11_EDGES_PER_READ){
        dth11_data->edges[dth11_data->num_edges].value = gpio_value;
        dth11_data->edges[dth11_data->num_edges++].ts = ktime_get_boottime_ns();

        if(dth11_data->num_edges >= DHT11_EDGES_PER_READ-1)
            complete(&dth11_data->completion);
    }

    return IRQ_HANDLED;
}

static int dht11_decode(DTH11_Data_t *dth11_data){
    int i;
    s64 t;
    uint8_t bits[DHT11_BITS_PER_READ];
    uint8_t temp_int=0, temp_dec=0, hum_int=0, hum_dec=0, checksum=0;
    
    for(i = 0; i < DHT11_BITS_PER_READ; i++){
        t = dth11_data->edges[2 * i + 2].ts - dth11_data->edges[2 * i + 1].ts;
        bits[i] = t > DHT11_THRESHOLD;
    }

    for(i = 0; i < 8; i++){
        hum_int  = (hum_int  << 1) | bits[i];
        hum_dec  = (hum_dec  << 1) | bits[8 + i];
        temp_int = (temp_int << 1) | bits[16 + i];
        temp_dec = (temp_dec << 1) | bits[24 + i];
        checksum = (checksum << 1) | bits[32 + i];
    }

    if (((hum_int + hum_dec + temp_int + temp_dec) & 0xff) != checksum){
        // printk("fail: invalid checksum\r\n");
        // printk("hum_int: 0x%x  hum_dec: 0x%x  temp_int: 0x%x  temp_dec: 0x%x  checksum: 0x%x\r\n",
        //         hum_int, hum_dec, temp_int, temp_dec, checksum);
        // for (i = 0; i < dth11_data->num_edges; i++)
        //     printk("edge[%d]: value=%d dt=%lld\n", i,
        //         dth11_data->edges[i].value,
        //         i ? dth11_data->edges[i].ts - dth11_data->edges[i-1].ts : 0);
        return -EIO;
    }
    
    dth11_data->hum_int = hum_int;
    dth11_data->hum_dec = hum_dec * 1000;
    dth11_data->temp_int = ((temp_dec & 0x80) ? -temp_int : temp_int);
    dth11_data->temp_dec = ((temp_dec & 0x80) ? -(temp_dec * 1000) : (temp_dec * 1000));

    return 0;
}

static int DTH11_ReadRaw(struct iio_dev *indio_dev, struct iio_chan_spec const *chan, int *val, int *val2, long mask){
    DTH11_Data_t *dth11_data = iio_priv(indio_dev);
    int ret;
    int try_count = 10;

    // 该重新采样了
    mutex_lock(&dth11_data->lock);
    if(dth11_data->timestamp + DHT11_DATA_VALID_TIME < ktime_get_boottime_ns()){
        // 处理器频率太低处理不了
        if (ktime_get_resolution_ns() > DHT11_MIN_TIMERES) {
            printk("timeresolution %dns too low\n", ktime_get_resolution_ns());
            mutex_unlock(&dth11_data->lock);
			return -EAGAIN;
		}
try:
        dth11_data->num_edges = 0;
        dth11_data->status = DTH11_WAIT;
		ret = gpiod_direction_output(dth11_data->data_gpiod, 0);
		if (ret < 0){
            mutex_unlock(&dth11_data->lock);
			return ret;
        }
		usleep_range(DHT11_START_TRANSMISSION_MIN, DHT11_START_TRANSMISSION_MAX);
        
		ret = gpiod_direction_input(dth11_data->data_gpiod);
		if (ret < 0){
            mutex_unlock(&dth11_data->lock);
			return ret;
        }

        reinit_completion(&dth11_data->completion);

        enable_irq(dth11_data->irq);

        ret = wait_for_completion_killable_timeout(&dth11_data->completion, HZ / 50);
        disable_irq(dth11_data->irq);

        if (ret == 0 && dth11_data->num_edges < DHT11_EDGES_PER_READ-1) {
            if(try_count-- > 0){
                goto try;
            }
            mutex_unlock(&dth11_data->lock);
			return -ETIMEDOUT;
        }
		else if (ret < 0){
            mutex_unlock(&dth11_data->lock);
			return ret;
        }

        ret = dht11_decode(dth11_data);
        if (ret < 0){
            if(try_count-- > 0){
                udelay(100);
                goto try;
            }
            mutex_unlock(&dth11_data->lock);
			return ret;
        }
        
        dth11_data->timestamp = ktime_get_boottime_ns();
    }

    switch(chan->type){
        case IIO_HUMIDITYRELATIVE:{
            *val = dth11_data->hum_int;
            *val2 = dth11_data->hum_dec * 1000;
            mutex_unlock(&dth11_data->lock);
            return IIO_VAL_INT_PLUS_MICRO;
        }
        case IIO_TEMP:{
            *val = dth11_data->temp_int;
            *val2 = dth11_data->temp_dec * 1000;
            mutex_unlock(&dth11_data->lock);
            return IIO_VAL_INT_PLUS_MICRO;
        }
        default:{
            mutex_unlock(&dth11_data->lock);
            return -EINVAL;
        }

    }

}

static struct iio_info indio_info = {
    .read_raw = DTH11_ReadRaw
};

static struct iio_chan_spec indio_channels[] = {
    DTH11_INDIO_CHAN(IIO_TEMP),
    DTH11_INDIO_CHAN(IIO_HUMIDITYRELATIVE)
};

static int DTH11_Probe(struct platform_device *pdev){
    int ret = -1;
    DTH11_Data_t *dth11_data;
    struct iio_dev * dth11_indio_dev;

    dth11_indio_dev = devm_iio_device_alloc(&pdev->dev, sizeof(*dth11_data));
    if (!dth11_indio_dev) {
        ret = -ENOMEM;
        goto fail_init;
    }

    dth11_data = iio_priv(dth11_indio_dev);
    if (!dth11_data) {
        ret = -ENOMEM;
        goto fail_init;
    }

    dth11_data->data_gpiod = devm_gpiod_get(&pdev->dev, "dth11", GPIOD_OUT_HIGH);
    if(IS_ERR(dth11_data->data_gpiod)) {
        ret = PTR_ERR(dth11_data->data_gpiod);
        goto fail_init;
    }

    dth11_data->irq = gpiod_to_irq(dth11_data->data_gpiod);
    if(dth11_data->irq < 0){
        ret = dth11_data->irq;
        goto fail_init;
    }

    dth11_data->timestamp = ktime_get_boottime_ns() - DHT11_DATA_VALID_TIME;
    dth11_data->num_edges = 0;
    dth11_data->status = DTH11_WAIT;

    mutex_init(&dth11_data->lock);
    init_completion(&dth11_data->completion);

    dth11_indio_dev->name         = "lqf,dht11";
    dth11_indio_dev->dev.parent   = &pdev->dev;
    dth11_indio_dev->modes        = INDIO_DIRECT_MODE;
    dth11_indio_dev->info         = &indio_info;
    dth11_indio_dev->channels     = indio_channels;
    dth11_indio_dev->num_channels = ARRAY_SIZE(indio_channels);

    ret = devm_request_irq(&pdev->dev, dth11_data->irq, DTH11_Handler, 
        IRQF_NO_AUTOEN | IRQF_TRIGGER_RISING | IRQF_TRIGGER_FALLING, "lqf_dht11_irq", dth11_data);
    if(ret < 0)
        goto fail_init;

    ret = devm_iio_device_register(&pdev->dev, dth11_indio_dev);
    if(ret < 0)
        goto fail_init;

    return 0;
    
fail_init:
    return ret;
}


static void DTH11_Remove(struct platform_device *pdev){
    (void)pdev; 
}

/*******************************************************************************************/

static struct platform_device_id Old_IdTable[] = {
    { "lqf,dht11", 0 },
    { /* Sentinel */ }
};

static struct of_device_id	MatchTable[] = {
    { .compatible = "lqf,dht11" },
    { /* Sentinel */ }
};

static struct platform_driver DTH11_Driver = {
    .driver = {
        .name = "dht11",
        .owner = THIS_MODULE,
        .of_match_table = of_match_ptr(MatchTable),
    },
    .id_table = Old_IdTable,
    .probe = DTH11_Probe,
    .remove = DTH11_Remove
};

static struct platform_driver * const drivers[] = {
	&DTH11_Driver
};

// 设备注册函数
static int __init MulChrdev_Init(void){
    return platform_register_drivers(drivers, ARRAY_SIZE(drivers));
}

static void __exit MulChrdev_Exit(void){
    platform_unregister_drivers(drivers, ARRAY_SIZE(drivers));
}

module_init(MulChrdev_Init);
module_exit(MulChrdev_Exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("lqf");
MODULE_DEVICE_TABLE(of, MatchTable);
