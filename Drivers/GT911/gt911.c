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
#include <linux/input/mt.h>
// #include <linux/iio/sysfs.h>

#define GT_CTRL_REG 	        0X8040  /* GT9147控制寄存器         */
#define GT_MODSW_REG 	        0X804D  /* GT9147模式切换寄存器        */
#define GT_9xx_CFGS_REG 	        0X8047  /* GT9147配置起始地址寄存器    */
#define GT_CHECK_REG 	        0X80FF  /* GT9147校验和寄存器       */
#define GT_PID_REG 		        0X8140  /* GT9147产品ID寄存器       */


#define GT_GSTID_REG 	        0X814E  /* GT9147当前检测到的触摸情况 */
#define GT_TP1_REG 		        0X814F  /* 第一个触摸点数据地址 */
#define GT_TP2_REG 		        0X8157	/* 第二个触摸点数据地址 */
#define GT_TP3_REG 		        0X815F  /* 第三个触摸点数据地址 */
#define GT_TP4_REG 		        0X8167  /* 第四个触摸点数据地址  */
#define GT_TP5_REG 		        0X816F	/* 第五个触摸点数据地址   */
#define MAX_SUPPORT_POINTS      5       /* 最多5点电容触摸 */

#define X_MAX                   1024
#define Y_MAX                   600
#define XY_REVERSE              0
#define TRIG_MODE               0

typedef struct {
    int irq;
    struct gpio_desc *int_gpiod;
    struct gpio_desc *rst_gpiod;
    struct input_dev *input_dev;
    struct regmap * reg_map;
    uint8_t touch_status, touch_num;
    uint8_t track_id[MAX_SUPPORT_POINTS];
    uint16_t x[MAX_SUPPORT_POINTS], y[MAX_SUPPORT_POINTS];
    int valid[MAX_SUPPORT_POINTS];
} GT911_Data_t;

static struct regmap_config regmap_conf = {
    .name = "gt911_regmap",
    .reg_bits = 16,
    .val_bits = 8,
};

static int GT911_Init(GT911_Data_t *gt911_data){
    int ret;
    uint8_t pid[4];

    // int-gpios = <&gpio1 9 GPIO_ACTIVE_LOW>;
    // rst-gpios = <&gpio5 9 GPIO_ACTIVE_LOW>;
    gpiod_set_value(gt911_data->int_gpiod, 0);
    gpiod_set_value(gt911_data->rst_gpiod, 1);

    msleep(10);

    gpiod_set_value(gt911_data->rst_gpiod, 0);

    msleep(10);

    // gpio_set_value(interrupt_gpio, 0);    /* 拉低INT引脚 */
    // msleep(50);

    gpiod_set_value(gt911_data->int_gpiod, 1);
    msleep(50);

    gpiod_direction_input(gt911_data->int_gpiod);

    ret = regmap_write(gt911_data->reg_map, GT_CTRL_REG, 2);
    if(ret < 0)
        return ret;

    msleep(100);

    ret = regmap_write(gt911_data->reg_map, GT_CTRL_REG, 0);
    if(ret < 0)
        return ret;

    msleep(100);

    ret = regmap_bulk_read(gt911_data->reg_map, GT_PID_REG, pid, ARRAY_SIZE(pid));
    if (ret < 0)
        return ret;

    printk("GT911 ID: %c%c%c%c\r\n", pid[0], pid[1], pid[2], pid[3]);

    return 0;
}

static irqreturn_t GT911_Threaded_Handler(int irq, void *dev_id){
    GT911_Data_t * gt911_data= (GT911_Data_t *)dev_id;
    uint8_t buf[5];
    uint8_t track_id[MAX_SUPPORT_POINTS];
    uint16_t x[MAX_SUPPORT_POINTS], y[MAX_SUPPORT_POINTS];
    int valid[MAX_SUPPORT_POINTS];
    int ret, i, j;
    unsigned int data;

    // printk("irq!!!\r\n");

    ret = regmap_read(gt911_data->reg_map, GT_GSTID_REG, &data);
    if(ret < 0)
        return IRQ_HANDLED;
    
    gt911_data->touch_status = (uint8_t)data;

    if(!(gt911_data->touch_status & 0x80)){
        return IRQ_HANDLED;                 // touch_status==0时直接返回，不可再写0，否则会出问题
    }

    gt911_data->touch_num = 0x0F & gt911_data->touch_status;
    gt911_data->touch_num = min_t(uint8_t, gt911_data->touch_num, (uint8_t)MAX_SUPPORT_POINTS);

    for(i = 0; i < MAX_SUPPORT_POINTS; i++)
        if(gt911_data->valid[i] == 1)
            gt911_data->valid[i] = 0;

    if(gt911_data->touch_num){
        for(i = 0; i < gt911_data->touch_num; i++){
            ret = regmap_bulk_read(gt911_data->reg_map, GT_TP1_REG + 8*i, buf, ARRAY_SIZE(buf));
            if(ret < 0)
                goto clear;

            x[i] = (buf[2] << 8) | buf[1];
            y[i] = (buf[4] << 8) | buf[3];
            track_id[i] = buf[0];
            valid[i] = 1;
            // printk("id: %d  x: %d  y: %d\r\n", id[i], x[i], y[i]);
        }

        for(i = 0; i < gt911_data->touch_num; i++){
            // 如果已存在，则更新，并标记有效
            for(j = 0; j < MAX_SUPPORT_POINTS; j++){
                if(gt911_data->track_id[j] == track_id[i] && gt911_data->valid[j] == 0){
                    gt911_data->valid[j] = 1;
                    valid[i] = 0;
                    gt911_data->x[j] = x[i];
                    gt911_data->y[j] = y[i];
                    break;
                }
            }
            // 如果不存在，则找空闲 slot 插入
            if(j == MAX_SUPPORT_POINTS && valid[i] == 1){
                for(j = 0; j < MAX_SUPPORT_POINTS; j++){
                    if(gt911_data->valid[j] == -1){
                        gt911_data->valid[j] = 1;
                        valid[i] = 0;
                        gt911_data->x[j] = x[i];
                        gt911_data->y[j] = y[i];
                        gt911_data->track_id[j] = track_id[i];
                        break;
                    }
                }
            }
        }
    }

    // 上报有效数据
    for(i = 0; i < MAX_SUPPORT_POINTS; i++){
        if(gt911_data->valid[i] >= 0){
            input_mt_slot(gt911_data->input_dev, i);
            input_mt_report_slot_state(gt911_data->input_dev, MT_TOOL_FINGER, gt911_data->valid[i]);
            
            if(gt911_data->valid[i]){
                input_report_abs(gt911_data->input_dev, ABS_MT_POSITION_X, gt911_data->x[i]);
                input_report_abs(gt911_data->input_dev, ABS_MT_POSITION_Y, gt911_data->y[i]);
            }
            else {
                gt911_data->valid[i] = -1;
            }
        }
    }

    input_mt_report_pointer_emulation(gt911_data->input_dev, true);
    input_sync(gt911_data->input_dev);

clear:
    ret = regmap_write(gt911_data->reg_map, GT_GSTID_REG, 0);       // 必须要清零GT_GSTID_REG来清除中断信号
    if(ret < 0)
        return IRQ_HANDLED;

    return IRQ_HANDLED;
}

static int GT911_Probe(struct i2c_client *client){
    int i, ret = -1;
    GT911_Data_t *gt911_data;

    gt911_data = devm_kzalloc(&client->dev, sizeof(GT911_Data_t), GFP_KERNEL);
    if (!gt911_data) {
        ret = -ENOMEM;
        goto fail_init;
    }

    for(i = 0; i < MAX_SUPPORT_POINTS; i++)
        gt911_data->valid[i] = -1;

    gt911_data->input_dev = devm_input_allocate_device(&client->dev);
    if(!gt911_data->input_dev) {
        ret = -ENOMEM;
        goto fail_init;
    }

    gt911_data->input_dev->name = "lqf_gt911";
    gt911_data->input_dev->id.bustype = BUS_I2C;
    gt911_data->input_dev->dev.parent = &client->dev;

    __set_bit(EV_KEY, gt911_data->input_dev->evbit);
    __set_bit(EV_ABS, gt911_data->input_dev->evbit);

    __set_bit(BTN_TOUCH, gt911_data->input_dev->keybit);
    __set_bit(ABS_X, gt911_data->input_dev->absbit);
    __set_bit(ABS_Y, gt911_data->input_dev->absbit);
    __set_bit(ABS_MT_POSITION_X, gt911_data->input_dev->absbit);
    __set_bit(ABS_MT_POSITION_Y, gt911_data->input_dev->absbit);

    // __set_bit(INPUT_PROP_DIRECT, gt911_data->input_dev->propbit);
    ret = input_mt_init_slots(gt911_data->input_dev, MAX_SUPPORT_POINTS, INPUT_MT_DIRECT);
    if (ret < 0) {
		goto fail_init;
	}
    
    input_set_abs_params(gt911_data->input_dev, ABS_X, 0, X_MAX, 0, 0);
    input_set_abs_params(gt911_data->input_dev, ABS_Y, 0, Y_MAX, 0, 0);
    input_set_abs_params(gt911_data->input_dev, ABS_MT_POSITION_X, 0, X_MAX, 0, 0);
	input_set_abs_params(gt911_data->input_dev, ABS_MT_POSITION_Y, 0, Y_MAX, 0, 0);

    gt911_data->int_gpiod = devm_gpiod_get(&client->dev, "int", GPIOD_OUT_HIGH);
    if(IS_ERR(gt911_data->int_gpiod)) {
        // printk("int_gpiod err\r\n");
        ret = PTR_ERR(gt911_data->int_gpiod);
        goto fail_init;
    }

    gt911_data->rst_gpiod = devm_gpiod_get(&client->dev, "rst", GPIOD_OUT_HIGH);
    if(IS_ERR(gt911_data->rst_gpiod)) {
        // printk("rst_gpiod err\r\n");
        ret = PTR_ERR(gt911_data->rst_gpiod);
        goto fail_init;
    }

    gt911_data->reg_map = devm_regmap_init_i2c(client, &regmap_conf);
    if (IS_ERR(gt911_data->reg_map)) {
        ret = PTR_ERR(gt911_data->reg_map);
        goto fail_init;
    }

    ret = GT911_Init(gt911_data);
    if(ret < 0)
        goto fail_init;

    gt911_data->irq = gpiod_to_irq(gt911_data->int_gpiod);
    if(gt911_data->irq < 0){
        ret = gt911_data->irq;
        goto fail_init;
    }

    i2c_set_clientdata(client, gt911_data);

    ret = input_register_device(gt911_data->input_dev);
    if(ret < 0)
        goto fail_init;

    // 最后开中断
    ret = devm_request_threaded_irq(&client->dev, gt911_data->irq, NULL, GT911_Threaded_Handler,
        IRQF_ONESHOT | IRQF_TRIGGER_FALLING, "lqf_key_irq", gt911_data);
    if(ret < 0){
        // printk("irq err\r\n");
        goto fail_init;
    }
    return 0;

fail_init:
    return ret;
}


static void GT911_Remove(struct i2c_client *client){
    GT911_Data_t *gt911_data = i2c_get_clientdata(client);

    input_unregister_device(gt911_data->input_dev);
}

/*******************************************************************************************/

static struct i2c_device_id Old_IdTable[] = {
    { "lqf,gt911", 0 },
    { /* Sentinel */ }
};

static struct of_device_id	MatchTable[] = {
    { .compatible = "lqf,gt911" },
    { /* Sentinel */ }
};

static struct i2c_driver GT911_Driver = {
    .driver = {
        .name = "gt911",
        .owner = THIS_MODULE,
        .of_match_table = of_match_ptr(MatchTable),
    },
    .id_table = Old_IdTable,
    .probe = GT911_Probe,
    .remove = GT911_Remove
};

// static struct platform_driver * const drivers[] = {
// 	&Key_Driver
// };

// 设备注册函数
static int __init Drvs_Init(void){
    return i2c_add_driver(&GT911_Driver);
}

static void __exit Drvs_Exit(void){
    i2c_del_driver(&GT911_Driver);
}

module_init(Drvs_Init);
module_exit(Drvs_Exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("lqf");
MODULE_DEVICE_TABLE(of, MatchTable);
MODULE_DESCRIPTION("GT911 Driver");
