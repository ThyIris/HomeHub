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
#include <linux/iio/consumer.h>
#include <linux/workqueue.h>
#include <linux/jiffies.h>
// #include <linux/iio/sysfs.h>

#define INTERVAL_MS         500
#define DEFAULT_THRESHOLD   50

typedef struct {
    struct miscdevice misc_device;
    struct iio_channel *iio_channel;
    struct mutex lock;
    struct wait_queue_head wait_queue;
    struct fasync_struct * fasync_struct;
    struct timer_list timer;
    struct work_struct work_struct;
    unsigned int percent;
    unsigned int threshold;
} MQ2_Data_t;

static int MQ2_Open(struct inode *inode, struct file *filp){
    return 0;
}

static ssize_t MQ2_Read(struct file *filp, char __user *buf, size_t count, loff_t *ppos){
    struct miscdevice *misc_dev = filp->private_data;
    MQ2_Data_t *mq2_data = container_of(misc_dev, MQ2_Data_t, misc_device);
    int ret;
    unsigned int percent = 0;
    unsigned int len = min(count, sizeof(percent));
    
    if(!count)
        return 0;

    mutex_lock(&mq2_data->lock);
    percent = mq2_data->percent;
    mutex_unlock(&mq2_data->lock);
    // printk("percent = %d\r\n", percent);
    ret = copy_to_user(buf, &percent, len);
    if(ret)
        return -EFAULT;
    
    return len;
}

static ssize_t MQ2_Write(struct file *filp, const char __user *buf, size_t count, loff_t *ppos){
    struct miscdevice *misc_dev = filp->private_data;
    MQ2_Data_t *mq2_data = container_of(misc_dev, MQ2_Data_t, misc_device);
    unsigned int threshold = 0;
    unsigned int len = min(count, sizeof(threshold));
    int ret;

    if(!count)
        return 0;

    ret = copy_from_user(&threshold, buf, len);
    if(ret)
        return -EFAULT;

    if(threshold > 100)
        threshold = 100;

    mutex_lock(&mq2_data->lock);
    mq2_data->threshold = threshold;
    mutex_unlock(&mq2_data->lock);

    return len;
}

static int MQ2_Fasync(int fd, struct file *filp, int on) {
    struct miscdevice *misc_dev = filp->private_data;
    MQ2_Data_t *mq2_data = container_of(misc_dev, MQ2_Data_t, misc_device);
    unsigned percent, threshold;
    int ret;

    ret = fasync_helper(fd, filp, on, &mq2_data->fasync_struct);
    if(ret < 0)
        return ret;

    mutex_lock(&mq2_data->lock);
    percent = mq2_data->percent;
    threshold = mq2_data->threshold;
    mutex_unlock(&mq2_data->lock);

    if(percent >= threshold && on){
        kill_fasync(&mq2_data->fasync_struct, SIGIO, POLL_IN);
    }
    
    return 0;
}

static unsigned int MQ2_Poll(struct file *filp, struct poll_table_struct *wait){
    struct miscdevice *misc_dev = filp->private_data;
    MQ2_Data_t *mq2_data = container_of(misc_dev, MQ2_Data_t, misc_device);
    unsigned int mask = 0;
	
	poll_wait(filp, &mq2_data->wait_queue, wait);      /*  加入到poll的等待队列中，一定要写在前面  */
	
    mutex_lock(&mq2_data->lock);
    if(mq2_data->percent >= mq2_data->threshold){
		mask |= POLLIN | POLLRDNORM;
	}
    mutex_unlock(&mq2_data->lock);

	return mask;
}

// Close
static int MQ2_Release(struct inode *inode, struct file *filp){
    struct miscdevice *misc_dev = filp->private_data;
    MQ2_Data_t *mq2_data = container_of(misc_dev, MQ2_Data_t, misc_device);

    return fasync_helper(-1, filp, 0, &mq2_data->fasync_struct);
}

static const struct file_operations f_ops = {
    .owner = THIS_MODULE,
    .open = MQ2_Open,
    .release = MQ2_Release,
    .read = MQ2_Read,
    .write = MQ2_Write,
    .poll = MQ2_Poll,
    .fasync = MQ2_Fasync
};

static void Timer_Handler(struct timer_list *t){
    MQ2_Data_t *mq2_data = container_of(t, MQ2_Data_t, timer);
    
    schedule_work(&mq2_data->work_struct);
    mod_timer(t, jiffies + msecs_to_jiffies(INTERVAL_MS));
}

static void Work_Func(struct work_struct *work){
    MQ2_Data_t *mq2_data = container_of(work, MQ2_Data_t, work_struct);
    int raw, val, ret;
    // int range_val, range_val2;
    // u64 temp;

    ret = iio_read_channel_raw(mq2_data->iio_channel, &raw);
    if (ret < 0){
        return;
    }

    // ret = iio_read_channel_scale(mq2_data->iio_channel, &range_val, &range_val2);
    // switch(ret){
    //     case IIO_VAL_INT:{
    //         mq2_data->percent = range_val * val / 330;
    //         break;
    //     }
    //     case IIO_VAL_INT_PLUS_MICRO: {
    //         temp = ((u64)1000000 * range_val + range_val2) * val;
    //         mq2_data->percent = div64_u64(temp, (u64)330 * 1000000);
    //         break;
    //     }
    //     case IIO_VAL_INT_PLUS_NANO: {
    //         temp = ((u64)1000000000 * range_val + range_val2) * val;
    //         mq2_data->percent = div64_u64(temp, (u64)330 * 1000000000);
    //         break;
    //     }
    //     default:{
    //         mutex_unlock(&mq2_data->lock);
    //         return;
    //     }
    // }
    
    ret = iio_convert_raw_to_processed(mq2_data->iio_channel, raw, &val, 1);
    if (ret)
        return;

    // printk("raw = %d  val = %d\r\n", raw, val);

    if(val > 3300)
        val = 3300;
    if(val < 0)
        val = 0;

    mutex_lock(&mq2_data->lock);

    mq2_data->percent = val * 100 / 3300;
    // printk("percent = %d\r\n", mq2_data->percent);

    if(mq2_data->percent >= mq2_data->threshold){
        mutex_unlock(&mq2_data->lock);
        kill_fasync(&mq2_data->fasync_struct, SIGIO, POLL_IN);
        wake_up_interruptible_poll(&mq2_data->wait_queue, POLLIN | POLLRDNORM);
        return;
    }
    
    mutex_unlock(&mq2_data->lock);
}

static int MQ2_Probe(struct platform_device *pdev){
    int ret = 0;
    MQ2_Data_t *mq2_data;

    mq2_data = devm_kzalloc(&pdev->dev, sizeof(MQ2_Data_t), GFP_KERNEL);
    if (!mq2_data) {
        ret = -ENOMEM;
        goto fail_init;
    }

    mq2_data->threshold = DEFAULT_THRESHOLD;

    platform_set_drvdata(pdev, mq2_data);

    mq2_data->iio_channel = devm_iio_channel_get(&pdev->dev, "mq2_adc");
	if (IS_ERR(mq2_data->iio_channel)) {
		ret = PTR_ERR(mq2_data->iio_channel);
		goto fail_init;
	}

    mutex_init(&mq2_data->lock);

    init_waitqueue_head(&mq2_data->wait_queue);

    timer_setup(&mq2_data->timer, Timer_Handler, 0);
    INIT_WORK(&mq2_data->work_struct, Work_Func);

    mod_timer(&mq2_data->timer, jiffies + msecs_to_jiffies(INTERVAL_MS));

    mq2_data->misc_device.name = "mq2";
    mq2_data->misc_device.parent = &pdev->dev;
    mq2_data->misc_device.minor = MISC_DYNAMIC_MINOR;
    mq2_data->misc_device.fops = &f_ops;
    ret = misc_register(&mq2_data->misc_device);
    if(ret < 0)
		goto fail_register;
    
    return 0;

fail_register:
    timer_shutdown_sync(&mq2_data->timer);
    cancel_work_sync(&mq2_data->work_struct);
fail_init:
    return ret;
}


static void MQ2_Remove(struct platform_device *pdev){
    MQ2_Data_t *mq2_data = platform_get_drvdata(pdev);

    timer_shutdown_sync(&mq2_data->timer);
    cancel_work_sync(&mq2_data->work_struct);
    misc_deregister(&mq2_data->misc_device);
}

/*******************************************************************************************/

static struct platform_device_id Old_IdTable[] = {
    { "lqf,mq-2", 0 },
    // { "icm20608", 0 },
    { /* Sentinel */ }
};

static struct of_device_id	MatchTable[] = {
    { .compatible = "lqf,mq-2" },
    { /* Sentinel */ }
};

static struct platform_driver MQ2_driver = {
	.driver = {
		.name = "mq2",
        .owner = THIS_MODULE,
		.of_match_table = of_match_ptr(MatchTable),
	},
	.probe = MQ2_Probe,
    .remove = MQ2_Remove,
    .id_table = Old_IdTable
};

static struct platform_driver * const drivers[] = {
	&MQ2_driver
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
MODULE_DESCRIPTION("MQ2 Driver");