#ifndef __DEVS_INIT_H

#define __DEVS_INIT_H

#include <linux/module.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <linux/device.h>
#include <linux/slab.h>
#include <linux/input.h>
#include <linux/interrupt.h>
#include <linux/regmap.h>

// 次设备信息：设备号、device指针、需要保存的数据
struct device_info{
    dev_t                   devt;
    struct device *         device;
    struct device_node *    device_node;
    int                     gpio_id;
    unsigned int            irq;
    struct tasklet_struct   tasklet;
    struct timer_list       timer;
    struct input_dev *      input_dev;
    unsigned int            input_code;
    void *                  protocol_client;
    struct regmap_config    regmap_conf;
    struct regmap *         regmap;
    struct mutex            lock;
};

// 同一设备组的所有注册信息、次设备数组指针及次设备个数
struct chr_devs{
    dev_t                   start_devt;
    uint32_t                start_minor;
    uint32_t                major;
    char *                  name;
    struct cdev             cdev;
    struct class *          class;
    struct device_info *    dev_info;
    uint32_t                dev_count;
};

int Devs_Init(struct chr_devs * char_devs, struct file_operations * f_ops, 
                char * name, uint32_t count, uint32_t minor_start);
void Devs_DeInit(struct chr_devs * char_devs);

int InputDev_Init(struct device_info * dev, char * dev_name, 
                    uint32_t * events, uint16_t ev_count, uint32_t code);
void InputDev_DeInit(struct device_info * dev);

#endif // !__DEVS_INIT_H