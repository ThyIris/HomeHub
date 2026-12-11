#include "irq.h"

irqreturn_t Key_Handler(int irq, void * data){
    struct device_info * dev_info = data;
    tasklet_schedule(&dev_info->tasklet);
    
    return IRQ_HANDLED;
}

void Key_Tasklet(unsigned long data){
    struct device_info * dev_info = (struct device_info *)data;
    
    mod_timer(&dev_info->timer, jiffies + msecs_to_jiffies(10));
}

int IRQ_Init(struct device_info * dev_info, char * irq_name){
    int ret;

    dev_info->irq = irq_of_parse_and_map(dev_info->device_node, 0);
    if(!dev_info->irq){
        ret = dev_info->irq;
        return ret;
    }

    ret = request_irq(dev_info->irq, Key_Handler, 
                IRQF_TRIGGER_RISING | IRQF_TRIGGER_FALLING, irq_name, dev_info);
    if(ret < 0)
        return ret;

    return 0;
}

void IRQ_DeInit(struct device_info * dev_info){
    free_irq(dev_info->irq, dev_info);
}
