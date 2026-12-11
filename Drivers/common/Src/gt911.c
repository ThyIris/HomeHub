#include "gt911.h"
#include <linux/of_gpio.h>
#include <linux/delay.h>
#include <linux/input/mt.h>

extern struct device_info gt911_dev;

static irqreturn_t GT911_ThreadHandler(int irq, void * dev_id){
    struct i2c_client * client = dev_id;
    int ret, i;
    uint8_t touch_status, touch_num;
    uint16_t x[MAX_SUPPORT_POINTS], y[MAX_SUPPORT_POINTS], id[MAX_SUPPORT_POINTS];
    uint8_t buf[MAX_SUPPORT_POINTS][5];

    touch_status = IIC_ReadByte(client, GT_GSTID_REG);
    if(touch_status == 0){
        return IRQ_HANDLED;                 // touch_status==0时直接返回，不可再写0，否则会出问题
    }
    else{
        touch_num = 0x0F & touch_status;
    }

    if(touch_num){
        for(i = 0; i < 1; i++){
            IIC_Read(client, GT_TP1_REG + 8*i, buf[i], 5);
            x[i] = (buf[i][2] << 8) | buf[i][1];
            y[i] = (buf[i][4] << 8) | buf[i][3];
            id[i] = buf[i][0];
            // printk("id: %d  x: %d  y: %d\r\n", id[i], x[i], y[i]);

            input_mt_slot(gt911_dev.input_dev, id[i]);
            input_mt_report_slot_state(gt911_dev.input_dev, MT_TOOL_FINGER, true);
            input_report_abs(gt911_dev.input_dev, ABS_MT_POSITION_X, x[i]);
		    input_report_abs(gt911_dev.input_dev, ABS_MT_POSITION_Y, y[i]);
        }
    }
    else{
        input_mt_slot(gt911_dev.input_dev, id[0]);
        input_mt_report_slot_state(gt911_dev.input_dev, MT_TOOL_FINGER, false);
    }

    input_mt_report_pointer_emulation(gt911_dev.input_dev, true);
    input_sync(gt911_dev.input_dev);

    ret = IIC_WriteByte(client, GT_GSTID_REG, 0);       // 必须要清零GT_GSTID_REG来清除中断信号
    if(ret < 0)
        return ret;

    return IRQ_HANDLED;
}

int GT911_Init(struct i2c_client * client){
    int ret;
    int interrupt_gpio = of_get_named_gpio(client->dev.of_node, "interrupt-gpios", 0);
    int reset_gpio = of_get_named_gpio(client->dev.of_node, "reset-gpios", 0);

    printk("GT911_Init\r\n");

    // 复位RST
    if(gpio_is_valid(reset_gpio)){
        printk("reset_gpio_request\r\n");
        ret = devm_gpio_request_one(&client->dev, 
                                    reset_gpio, 
                                    GPIOF_OUT_INIT_HIGH, 
                                    "reset-gpios");
        if(ret < 0){
            printk("gpio request error\r\n");
            return ret;
        }
    }
    else{
        printk("gpio_invalid\r\n");
        return -EBUSY;
    }

    if(gpio_is_valid(interrupt_gpio)){
        printk("interrupt_gpio_request\r\n");
        ret = devm_gpio_request_one(&client->dev, 
                                    interrupt_gpio, 
                                    GPIOF_OUT_INIT_HIGH, 
                                    "interrupt-gpios");
        if(ret < 0){
            printk("gpio request error\r\n");
            return ret;
        }
    }
    else{
        printk("gpio_invalid\r\n");
        return -EBUSY;
    }

    gpio_set_value(reset_gpio, 0); /* 复位GT9147 */
    msleep(10);
    gpio_set_value(reset_gpio, 1); /* 停止复位GT9147 */
    msleep(10);
    gpio_set_value(interrupt_gpio, 0);    /* 拉低INT引脚 */
    msleep(50);
    gpio_direction_input(interrupt_gpio); /* INT引脚设置为输入 */

    // 初始化IC
    printk("IC_init\r\n");

    ret = IIC_WriteByte(client, GT_CTRL_REG, 2);
    if(ret < 0)
        return ret;
    msleep(100);

    ret = IIC_WriteByte(client, GT_CTRL_REG, 0);
    if(ret < 0)
        return ret;
    msleep(100);

    printk("ID: %d\r\n", IIC_ReadByte(client, GT_PID_REG));
    
    // uint8_t i;
    // for(i = 0; i < 6; i++)
    //     printk("%x\r\n", IIC_ReadByte(client, GT_9xx_CFGS_REG+1+i));
    // 初始化INT引脚
    ret = devm_request_threaded_irq(&client->dev, 
                            client->irq, 
                            NULL, 
                            GT911_ThreadHandler,
                            IRQF_TRIGGER_FALLING | IRQF_ONESHOT, 
                            "gt911_interrupt", 
                            client);
    if(ret < 0)
        return ret;

    return 0;
}