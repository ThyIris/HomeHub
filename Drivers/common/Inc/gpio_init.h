#ifndef __GPIO_INIT_H

#define __GPIO_INIT_H

#include <linux/of.h>
#include <linux/of_gpio.h>
#include <linux/gpio.h>

#include "devs_init.h"

int GPIO_Init(struct device_info * dev_info, char * gpio_name);
void GPIO_DeInit(struct device_info * dev_info);

#endif // !__GPIO_INIT_H