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
    int irq;
    struct wait_queue_head wait_queue;
    struct fasync_struct * fasync_struct;
    struct timer_list timer;
} BarDetect_Data_t;

static int BarDetect_Open(struct inode *inode, struct file *filp){
    return 0;
}

static ssize_t BarDetect_Read(struct file *filp, char __user *buf, size_t count, loff_t *ppos){
    struct miscdevice *misc_dev = filp->private_data;
    BarDetect_Data_t *bardetect_data = container_of(misc_dev, BarDetect_Data_t, misc_device);
    int val;
    size_t len = min(count, sizeof(val));
    int ret;

    if(!count)
        return 0;

    val = gpiod_get_value(bardetect_data->gpiod);

    ret = copy_to_user(buf, &val, len);
    if(ret)
        return -EFAULT;

    return len;
}

static unsigned int BarDetect_Poll(struct file *filp, struct poll_table_struct *wait){
    struct miscdevice *misc_dev = filp->private_data;
    BarDetect_Data_t *bardetect_data = container_of(misc_dev, BarDetect_Data_t, misc_device);
    unsigned int mask = 0;
	
	poll_wait(filp, &bardetect_data->wait_queue, wait);      /*  加入到poll的等待队列中，一定要写在前面  */
	if(gpiod_get_value(bardetect_data->gpiod)){
		mask |= POLLIN | POLLRDNORM;
	}

	return mask;
}

static int BarDetect_Fasync(int fd, struct file *filp, int on) {
    struct miscdevice *misc_dev = filp->private_data;
    BarDetect_Data_t *bardetect_data = container_of(misc_dev, BarDetect_Data_t, misc_device);
    int ret;

    ret = fasync_helper(fd, filp, on, &bardetect_data->fasync_struct);
    if(ret < 0)
        return ret;

    if(gpiod_get_value(bardetect_data->gpiod) && on)
        kill_fasync(&bardetect_data->fasync_struct, SIGIO, POLL_IN);
    
    return 0;
}

// Close
static int BarDetect_Release(struct inode *inode, struct file *filp){
    struct miscdevice *misc_dev = filp->private_data;
    BarDetect_Data_t *bardetect_data = container_of(misc_dev, BarDetect_Data_t, misc_device);

    return fasync_helper(-1, filp, 0, &bardetect_data->fasync_struct);
}

static const struct file_operations f_ops = {
    .owner = THIS_MODULE,
    .open = BarDetect_Open,
    .release = BarDetect_Release,
    .read = BarDetect_Read,
    .poll = BarDetect_Poll,
    .fasync = BarDetect_Fasync
};

static irqreturn_t BarDetect_Handler(int irq, void *dev_id) {
    BarDetect_Data_t *bardetect_data = (BarDetect_Data_t *)dev_id;

    if(gpiod_get_value(bardetect_data->gpiod)){
        // printk("IRQ!!!\r\n");
        mod_timer(&bardetect_data->timer, jiffies + msecs_to_jiffies(10));
    }

    return IRQ_HANDLED;
}

static void BarDetect_Timer_Handler(struct timer_list * t){
    BarDetect_Data_t *bardetect_data = container_of(t, BarDetect_Data_t, timer);

    if(gpiod_get_value(bardetect_data->gpiod)){
        wake_up_interruptible_poll(&bardetect_data->wait_queue, POLLIN | POLLRDNORM);
        kill_fasync(&bardetect_data->fasync_struct, SIGIO, POLL_IN);
    }
}

static int BarDetect_Probe(struct platform_device *pdev){
    int ret = 0;
    BarDetect_Data_t *bardetect_data;

    bardetect_data = devm_kzalloc(&pdev->dev, sizeof(BarDetect_Data_t), GFP_KERNEL);
    if (!bardetect_data) {
        ret = -ENOMEM;
        goto fail_init;
    }

    platform_set_drvdata(pdev, bardetect_data);

    init_waitqueue_head(&bardetect_data->wait_queue);
    
    bardetect_data->gpiod = devm_gpiod_get(&pdev->dev, "detect", GPIOD_IN);
    if(IS_ERR(bardetect_data->gpiod)) {
        ret = PTR_ERR(bardetect_data->gpiod);
        goto fail_init;
    }

    bardetect_data->irq = gpiod_to_irq(bardetect_data->gpiod);
    if(bardetect_data->irq < 0){
        ret = bardetect_data->irq;
        goto fail_init;
    }

    timer_setup(&bardetect_data->timer, BarDetect_Timer_Handler, 0);

    ret = devm_request_threaded_irq(&pdev->dev, bardetect_data->irq, NULL, BarDetect_Handler, 
                        IRQF_ONESHOT | IRQF_TRIGGER_RISING | IRQF_TRIGGER_FALLING, "Barrier_detect", bardetect_data);
    if(ret < 0)
        goto fail_init;

    bardetect_data->misc_device.name = "barrier_detect";
    bardetect_data->misc_device.parent = &pdev->dev;
    bardetect_data->misc_device.minor = MISC_DYNAMIC_MINOR;
    bardetect_data->misc_device.fops = &f_ops;
    ret = misc_register(&bardetect_data->misc_device);
    if(ret < 0)
		goto fail_init;
    
fail_init:
    return ret;
}


static void BarDetect_Remove(struct platform_device *pdev){
    BarDetect_Data_t *bardetect_data = platform_get_drvdata(pdev);

    timer_shutdown_sync(&bardetect_data->timer);
    misc_deregister(&bardetect_data->misc_device);
}

/*******************************************************************************************/

static struct platform_device_id Old_IdTable[] = {
    { "lqf,barrier_detect", 0 },
    // { "icm20608", 0 },
    { /* Sentinel */ }
};

static struct of_device_id	MatchTable[] = {
    { .compatible = "lqf,barrier_detect" },
    { /* Sentinel */ }
};

static struct platform_driver BarDetect_driver = {
	.driver = {
		.name = "barrier_detect",
        .owner = THIS_MODULE,
		.of_match_table = of_match_ptr(MatchTable),
	},
	.probe = BarDetect_Probe,
    .remove = BarDetect_Remove,
    .id_table = Old_IdTable
};

static struct platform_driver * const drivers[] = {
	&BarDetect_driver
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
MODULE_DESCRIPTION("Barrier Detection Driver");