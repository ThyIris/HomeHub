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

#define DEFAULT_INTERVAL_MS     500
#define DEFAULT_TIMES           3

#define BEEP_IOC_MAGIC  'x'

// 无参数命令，使用 _IO
#define CMD_BEEP_RING          _IO(BEEP_IOC_MAGIC, 0)

// 传递 unsigned long 类型的值，使用 _IOW。注意第三个参数是类型，不是变量名
#define CMD_SET_INTERVAL_MS    _IOW(BEEP_IOC_MAGIC, 1, unsigned long)

#define CMD_SET_TIMES          _IOW(BEEP_IOC_MAGIC, 2, unsigned long)

typedef struct {
    struct miscdevice misc_device;
    struct gpio_desc *gpiod;
    spinlock_t lock;
    struct timer_list timer;
    wait_queue_head_t wait_queue;
    unsigned int interval_ms;
    unsigned long times;
    unsigned long times_rest;
    int gpio_value;
} Beep_Data_t;

static int Beep_Open(struct inode *inode, struct file *filp){
    return 0;
}

static long Beep_Ioctl(struct file * filp, unsigned int cmd, unsigned long arg){
    struct miscdevice *misc_dev = filp->private_data;
    Beep_Data_t *beep_data = container_of(misc_dev, Beep_Data_t, misc_device);
    
    switch(cmd){
        case CMD_BEEP_RING: {
            spin_lock_bh(&beep_data->lock);

            beep_data->times_rest = beep_data->times;
            if(beep_data->times_rest)
                mod_timer(&beep_data->timer, jiffies + msecs_to_jiffies(beep_data->interval_ms));
            
            spin_unlock_bh(&beep_data->lock);
            break;
        }
        case CMD_SET_INTERVAL_MS: {
            if(arg < 100 || arg > 60000)
                return -EINVAL;
            spin_lock_bh(&beep_data->lock);
            beep_data->interval_ms = arg;
            spin_unlock_bh(&beep_data->lock);
            break;
        }
        case CMD_SET_TIMES: {
            if(arg > 10)
                return -EINVAL;
            spin_lock_bh(&beep_data->lock);
            beep_data->times = arg;
            spin_unlock_bh(&beep_data->lock);
            break;
        }
        default:
            return -EINVAL;
    }

    return 0;
}

static unsigned int Beep_Poll(struct file *filp, struct poll_table_struct *wait){
    struct miscdevice *misc_dev = filp->private_data;
    Beep_Data_t *beep_data = container_of(misc_dev, Beep_Data_t, misc_device);
    unsigned int mask = 0;
	
	poll_wait(filp, &beep_data->wait_queue, wait);      /*  加入到poll的等待队列中，一定要写在前面  */
	
    spin_lock_bh(&beep_data->lock);
    if(beep_data->times_rest == 0 && beep_data->gpio_value == 0){
		mask |= POLLOUT | POLLWRNORM;
	}
    spin_unlock_bh(&beep_data->lock);

	return mask;
}

// Close
static int Beep_Release(struct inode *inode, struct file *filp){
    return 0;
}

static const struct file_operations f_ops = {
    .owner = THIS_MODULE,
    .open = Beep_Open,
    .release = Beep_Release,
    .unlocked_ioctl = Beep_Ioctl,
    .poll = Beep_Poll
};

static void Beep_Timer_Handler(struct timer_list * t){
    Beep_Data_t *beep_data = container_of(t, Beep_Data_t, timer);

    spin_lock_bh(&beep_data->lock);

    beep_data->gpio_value = !beep_data->gpio_value;
    gpiod_set_value(beep_data->gpiod, beep_data->gpio_value);

    if(beep_data->gpio_value && beep_data->times_rest > 0)
        beep_data->times_rest--;

    if(beep_data->times_rest || beep_data->gpio_value)
        mod_timer(&beep_data->timer, jiffies + msecs_to_jiffies(beep_data->interval_ms));
    else {
        beep_data->gpio_value = 0;
        gpiod_set_value(beep_data->gpiod, beep_data->gpio_value);
        wake_up_interruptible_poll(&beep_data->wait_queue, POLLOUT | POLLWRNORM);
    }

    spin_unlock_bh(&beep_data->lock);
}

static int Beep_Probe(struct platform_device *pdev){
    int ret = -1;
    Beep_Data_t *beep_data;

    beep_data = devm_kzalloc(&pdev->dev, sizeof(Beep_Data_t), GFP_KERNEL);
    if (!beep_data) {
        ret = -ENOMEM;
        goto fail_init;
    }

    beep_data->interval_ms = DEFAULT_INTERVAL_MS;
    beep_data->times = DEFAULT_TIMES;

    platform_set_drvdata(pdev, beep_data);
    
    beep_data->gpiod = devm_gpiod_get(&pdev->dev, "beep", GPIOD_OUT_LOW);
    if(IS_ERR(beep_data->gpiod)) {
        ret = PTR_ERR(beep_data->gpiod);
        goto fail_init;
    }

    spin_lock_init(&beep_data->lock);
    init_waitqueue_head(&beep_data->wait_queue);
    timer_setup(&beep_data->timer, Beep_Timer_Handler, 0);

    beep_data->misc_device.name = "beep";
    beep_data->misc_device.parent = &pdev->dev;
    beep_data->misc_device.minor = MISC_DYNAMIC_MINOR;
    beep_data->misc_device.fops = &f_ops;
    ret = misc_register(&beep_data->misc_device);
    if(ret < 0)
		goto fail_init;
    
fail_init:
    return ret;
}


static void Beep_Remove(struct platform_device *pdev){
    Beep_Data_t *beep_data = platform_get_drvdata(pdev);

    timer_shutdown_sync(&beep_data->timer);
    gpiod_set_value(beep_data->gpiod, 0);
    misc_deregister(&beep_data->misc_device);
}

/*******************************************************************************************/

static struct platform_device_id Old_IdTable[] = {
    { "lqf,beep", 0 },
    // { "icm20608", 0 },
    { /* Sentinel */ }
};

static struct of_device_id	MatchTable[] = {
    { .compatible = "lqf,beep" },
    { /* Sentinel */ }
};

static struct platform_driver Beep_driver = {
	.driver = {
		.name = "beep",
        .owner = THIS_MODULE,
		.of_match_table = of_match_ptr(MatchTable),
	},
	.probe = Beep_Probe,
    .remove = Beep_Remove,
    .id_table = Old_IdTable
};

static struct platform_driver * const drivers[] = {
	&Beep_driver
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
MODULE_DESCRIPTION("Beep Driver");