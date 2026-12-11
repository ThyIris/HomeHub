#include "gpio_init.h"

// gpio_name为设备树中gpio配置属性的名字
int GPIO_Init(struct device_info * dev_info, char * gpio_name){
    int ret;
    
    dev_info->gpio_id = of_get_named_gpio(dev_info->device_node, gpio_name, 0);
    if(!gpio_is_valid(dev_info->gpio_id)){
        ret = dev_info->gpio_id;
        return ret;
    }
    
    ret = gpio_request(dev_info->gpio_id, gpio_name);
    if(ret < 0)
        return ret;

    ret = gpio_direction_input(dev_info->gpio_id);
    if(ret < 0){
        gpio_free(dev_info->gpio_id);
        return ret;
    }
    return 0;
}

void GPIO_DeInit(struct device_info * dev_info){
    gpio_free(dev_info->gpio_id);
}