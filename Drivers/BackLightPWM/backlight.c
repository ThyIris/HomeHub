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
#include <linux/pwm.h>
// #include <linux/iio/sysfs.h>

#define DEFAULT_DUTY    50

typedef struct {
    struct miscdevice misc_device;
    struct pwm_device *pwm;
    struct pwm_state state;
    struct mutex lock;
} Backlight_Data_t;

static int LightStrip_Open(struct inode *inode, struct file *filp){
    return 0;
}

static ssize_t LightStrip_Write(struct file *filp, const char __user *buf, size_t count, loff_t *ppos){
    struct miscdevice *misc_dev = filp->private_data;
    Backlight_Data_t *backlight_data = container_of(misc_dev, Backlight_Data_t, misc_device);
    int ret;
    unsigned long duty = 0;
    unsigned int len = min(sizeof(duty), count);
    
    if(!count)
        return 0;

    ret = copy_from_user(&duty, buf, len);
    if(ret)
        return -EFAULT;

    if(duty > 100){
        return -EINVAL;
    }

    mutex_lock(&backlight_data->lock);

    backlight_data->state.duty_cycle = div_u64(backlight_data->state.period * duty, 100);

    ret = pwm_apply_might_sleep(backlight_data->pwm, &backlight_data->state);
	if (ret < 0){
        mutex_unlock(&backlight_data->lock);
		return ret;
    }
    mutex_unlock(&backlight_data->lock);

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

static int Backlight_Probe(struct platform_device *pdev){
    int ret;
    Backlight_Data_t *backlight_data;

    backlight_data = devm_kzalloc(&pdev->dev, sizeof(Backlight_Data_t), GFP_KERNEL);
    if (!backlight_data) {
        ret = -ENOMEM;
        goto fail_init;
    }

    platform_set_drvdata(pdev, backlight_data);
    
    mutex_init(&backlight_data->lock);
    
    backlight_data->pwm = devm_pwm_get(&pdev->dev, "backlight-pwm");
	if (IS_ERR(backlight_data->pwm)) {
		ret = PTR_ERR(backlight_data->pwm);
		goto fail_init;
	}

	pwm_init_state(backlight_data->pwm, &backlight_data->state);
    if (!backlight_data->state.period) {
        ret = -EINVAL;
        goto fail_init;
    }

    backlight_data->state.duty_cycle = div_u64(backlight_data->state.period * DEFAULT_DUTY, 100);;
    backlight_data->state.enabled = true;

    ret = pwm_apply_might_sleep(backlight_data->pwm, &backlight_data->state);
	if (ret < 0)
		goto fail_init;

    backlight_data->misc_device.name = "backlight";
    backlight_data->misc_device.parent = &pdev->dev;
    backlight_data->misc_device.minor = MISC_DYNAMIC_MINOR;
    backlight_data->misc_device.fops = &f_ops;
    ret = misc_register(&backlight_data->misc_device);
    if(ret < 0)
		goto fail_init;
    
fail_init:
    return ret;
}


static void Backlight_Remove(struct platform_device *pdev){
    Backlight_Data_t *backlight_data = platform_get_drvdata(pdev);

    backlight_data->state.enabled = false;
    pwm_apply_might_sleep(backlight_data->pwm, &backlight_data->state);

    misc_deregister(&backlight_data->misc_device);
}

/*******************************************************************************************/

static struct platform_device_id Old_IdTable[] = {
    { "lqf,backlight", 0 },
    // { "icm20608", 0 },
    { /* Sentinel */ }
};

static struct of_device_id	MatchTable[] = {
    { .compatible = "lqf,backlight" },
    { /* Sentinel */ }
};

static struct platform_driver Backlight_driver = {
	.driver = {
		.name = "backlight",
        .owner = THIS_MODULE,
		.of_match_table = of_match_ptr(MatchTable),
	},
	.probe = Backlight_Probe,
    .remove = Backlight_Remove,
    .id_table = Old_IdTable
};

static struct platform_driver * const drivers[] = {
	&Backlight_driver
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
