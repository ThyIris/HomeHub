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
#include <linux/serdev.h>
#include <linux/wait.h>
#include <linux/poll.h>
#include <linux/miscdevice.h>
// #include <linux/iio/sysfs.h>

typedef struct {
    struct miscdevice misc_device;
    struct gpio_desc *gpiod;
} LightStrip_Data_t;

static int LightStrip_Open(struct inode *inode, struct file *filp){
    return 0;
}

static ssize_t LightStrip_Write(struct file *filp, const char __user *buf, size_t count, loff_t *ppos){
    struct miscdevice *misc_dev = filp->private_data;
    LightStrip_Data_t *light_data = container_of(misc_dev, LightStrip_Data_t, misc_device);
    int ret;
    char cmd;
    
    if(!count)
        return 0;

    ret = get_user(cmd, buf);
    if(ret)
        return -EFAULT;

    switch(cmd){
        case '0':{
            gpiod_set_value(light_data->gpiod, 0);
            break;
        }
        case '1':{
            gpiod_set_value(light_data->gpiod, 1);
            break;
        }
        default:
            return -EINVAL;
    }

    return count;
}

// Close
static int LightStrip_Release(struct inode *inode, struct file *filp){
    return 0;
}

static const struct file_operations f_ops = {
    .owner = THIS_MODULE,
    .open = LightStrip_Open,
    .release = LightStrip_Release,
    .write = LightStrip_Write
};

static int LightStrip_Probe(struct platform_device *pdev){
    int ret = -1;
    LightStrip_Data_t *light_data;

    light_data = devm_kzalloc(&pdev->dev, sizeof(LightStrip_Data_t), GFP_KERNEL);
    if (!light_data) {
        ret = -ENOMEM;
        goto fail_init;
    }

    platform_set_drvdata(pdev, light_data);
    
    light_data->gpiod = devm_gpiod_get(&pdev->dev, "light", GPIOD_OUT_LOW);
    if(IS_ERR(light_data->gpiod)) {
        ret = PTR_ERR(light_data->gpiod);
        goto fail_init;
    }

    light_data->misc_device.name = "light_strip";
    light_data->misc_device.parent = &pdev->dev;
    light_data->misc_device.minor = MISC_DYNAMIC_MINOR;
    light_data->misc_device.fops = &f_ops;
    ret = misc_register(&light_data->misc_device);
    if(ret < 0)
		goto fail_init;
    
fail_init:
    return ret;
}


static void LightStrip_Remove(struct platform_device *pdev){
    LightStrip_Data_t *light_data = platform_get_drvdata(pdev);

    misc_deregister(&light_data->misc_device);
}

/*******************************************************************************************/

static struct platform_device_id Old_IdTable[] = {
    { "lqf,LightStrip", 0 },
    // { "icm20608", 0 },
    { /* Sentinel */ }
};

static struct of_device_id	MatchTable[] = {
    { .compatible = "lqf,LightStrip" },
    { /* Sentinel */ }
};

static struct platform_driver LightStrip_driver = {
	.driver = {
		.name = "LightStrip",
        .owner = THIS_MODULE,
		.of_match_table = of_match_ptr(MatchTable),
	},
	.probe = LightStrip_Probe,
    .remove = LightStrip_Remove,
    .id_table = Old_IdTable
};

static struct platform_driver * const drivers[] = {
	&LightStrip_driver
};

// 设备注册函数
static int __init Drvs_Init(void){
    return platform_register_drivers(drivers, ARRAY_SIZE(drivers));
}

static void __exit Drvs_Exit(void){
    platform_unregister_drivers(drivers, ARRAY_SIZE(drivers));
}

module_init(Drvs_Init);
module_exit(Drvs_Exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("lqf");
MODULE_DEVICE_TABLE(of, MatchTable);
MODULE_DESCRIPTION("Light Strip Driver");