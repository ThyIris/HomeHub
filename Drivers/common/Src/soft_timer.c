#include "soft_timer.h"

void Key_SoftTimerHandler(unsigned long data){
    struct device_info * dev_info = (struct device_info *)data;

    if(gpio_get_value(dev_info->gpio_id) == 0){
        input_report_key(dev_info->input_dev, dev_info->input_code, 1);
        input_sync(dev_info->input_dev);
    }
    else{
        input_report_key(dev_info->input_dev, dev_info->input_code, 0);
        input_sync(dev_info->input_dev);
    }
}