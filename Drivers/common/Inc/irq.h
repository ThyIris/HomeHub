#ifndef __IRQ_H

#define __IRQ_H

#include <linux/of_irq.h>
#include <linux/interrupt.h>

#include "devs_init.h"

irqreturn_t Key_Handler(int irq, void * data);
void Key_Tasklet(unsigned long data);
int IRQ_Init(struct device_info * dev_info, char * irq_name);
void IRQ_DeInit(struct device_info * dev_info);

#endif