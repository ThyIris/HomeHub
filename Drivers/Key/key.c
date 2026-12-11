#include <linux/module.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <linux/uaccess.h>
#include <linux/device.h>
#include <linux/io.h>
#include <linux/of.h>
#include <linux/of_gpio.h>
#include <linux/of_irq.h>
#include <linux/gpio.h>
#include <linux/timer.h>
#include <linux/ioctl.h>
#include <linux/input.h>
#include <linux/interrupt.h>
#include <linux/platform_device.h>
#include <linux/i2c.h>
#include <linux/spi/spi.h>
#include <linux/regmap.h>
#include <linux/iio/iio.h>
// #include <linux/iio/sysfs.h>

typedef struct {
    int gpio_valid_pre;
    int irq;
    struct timer_list timer;
    struct gpio_desc *key_gpio_desc;
    struct input_dev *key_input_dev;
} Key_Input_Data_t;

static irqreturn_t Key_Handler(int irq, void *dev_id){
    Key_Input_Data_t *key_data = (Key_Input_Data_t *)dev_id;
    int ret;

    ret = gpiod_get_value(key_data->key_gpio_desc);
    if(ret < 0)
        return IRQ_NONE;

    key_data->gpio_valid_pre = ret;
    mod_timer(&key_data->timer, jiffies + msecs_to_jiffies(8));

    return IRQ_HANDLED;
}

static void Key_Timer_Handler(struct timer_list * t){
    Key_Input_Data_t *key_data = container_of(t, Key_Input_Data_t, timer);
    int gpio_valid = gpiod_get_value(key_data->key_gpio_desc);
    if(gpio_valid < 0)
        return;

    if(key_data->gpio_valid_pre == gpio_valid){
        input_report_key(key_data->key_input_dev, KEY_ENTER, gpio_valid);
        input_sync(key_data->key_input_dev);
    }
    key_data->gpio_valid_pre = gpio_valid;
}

static int Key_Probe(struct platform_device *pdev){
    int ret = -1;
    Key_Input_Data_t *key_data;

    key_data = devm_kzalloc(&pdev->dev, sizeof(Key_Input_Data_t), GFP_KERNEL);
    if (!key_data) {
        ret = -ENOMEM;
        goto fail_init;
    }

    platform_set_drvdata(pdev, key_data);

    key_data->key_input_dev = devm_input_allocate_device(&pdev->dev);
    if(!key_data->key_input_dev) {
        ret = -ENOMEM;
        goto fail_init;
    }

    key_data->key_input_dev->name = "lqf_key";

    __set_bit(EV_KEY, key_data->key_input_dev->evbit);
    __set_bit(EV_REP, key_data->key_input_dev->evbit);

    // 500ms 识别为长按，50ms 上报一次 EV_REP
    input_enable_softrepeat(key_data->key_input_dev, 500, 50);

    __set_bit(KEY_ENTER, key_data->key_input_dev->keybit);

    key_data->key_gpio_desc = devm_gpiod_get(&pdev->dev, "key", GPIOD_IN);
    if(IS_ERR(key_data->key_gpio_desc)) {
        ret = PTR_ERR(key_data->key_gpio_desc);
        goto fail_init;
    }

    key_data->irq = gpiod_to_irq(key_data->key_gpio_desc);
    if(key_data->irq < 0){
        ret = key_data->irq;
        goto fail_init;
    }
    timer_setup(&key_data->timer, Key_Timer_Handler, 0);

    ret = input_register_device(key_data->key_input_dev);
    if(ret < 0)
        goto fail_del_timer;

    // 最后开中断
    ret = devm_request_irq(&pdev->dev, key_data->irq, Key_Handler, 
        IRQF_TRIGGER_RISING | IRQF_TRIGGER_FALLING, "lqf_key_irq", key_data);
    if(ret < 0)
        goto fail_del_timer;

    return 0;

fail_del_timer:
    timer_shutdown_sync(&key_data->timer);
fail_init:
    return ret;
}


static void Key_Remove(struct platform_device *pdev){
    Key_Input_Data_t *key_data = platform_get_drvdata(pdev);

    disable_irq(key_data->irq);           // 先禁中断，防止重新激活 timer
    timer_shutdown_sync(&key_data->timer);
    // input_unregister_device(key_data->key_input_dev);
}

/*******************************************************************************************/

static struct platform_device_id Old_IdTable[] = {
    { "lqf,key", 0 },
    { /* Sentinel */ }
};

static struct of_device_id	MatchTable[] = {
    { .compatible = "lqf,key" },
    { /* Sentinel */ }
};

static struct platform_driver Key_Driver = {
    .driver = {
        .name = "Key",
        .owner = THIS_MODULE,
        .of_match_table = of_match_ptr(MatchTable),
    },
    .id_table = Old_IdTable,
    .probe = Key_Probe,
    .remove = Key_Remove
};

static struct platform_driver * const drivers[] = {
	&Key_Driver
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
