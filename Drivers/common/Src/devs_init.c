#include "devs_init.h"

int Devs_Init(struct chr_devs * char_devs, struct file_operations * f_ops, 
                char * name, uint32_t count, uint32_t minor_start){
    int ret;
    uint32_t i;

    char_devs->start_minor  = minor_start;
    char_devs->name         = name;
    char_devs->dev_count    = count;
    char_devs->dev_info = kmalloc(count * sizeof(struct device_info), GFP_KERNEL);
    if(char_devs->dev_info == NULL){
        ret = -EFAULT;
        goto FAIL_MALLOC;
    }
    memset(char_devs->dev_info, 0, sizeof(struct device_info));
    
    // 如果定义了MAJOR主设备号
#ifndef CHARDEV_MAJOR
    ret = alloc_chrdev_region(&char_devs->start_devt, 
                                char_devs->start_minor, 
                                char_devs->dev_count, 
                                char_devs->name);
    char_devs->major = MAJOR(char_devs->start_devt);  
// 如果没有定义
#else
    char_devs->major = CHARDEV_MAJOR;
    char_devs->start_devt = MKDEV(char_devs->major, char_devs->start_minor);
    ret = register_chrdev_region(char_devs->start_devt, 
                                    char_devs->dev_count, 
                                    char_devs->name);
#endif
    if(ret < 0){
        goto FAIL_REGISTER;
    }

    // Ops注册进内核
    cdev_init(&char_devs->cdev, f_ops);
    ret = cdev_add(&char_devs->cdev, char_devs->start_devt, char_devs->dev_count);
    if(ret < 0){
        goto FAIL_CDEV;
    }

    // 创建设备类
    char_devs->class = class_create(THIS_MODULE, char_devs->name);
    if(IS_ERR(char_devs->class)){
        ret = PTR_ERR(char_devs->class);
        goto FAIL_CLASS;
    }

    // 循环创建多个次设备
    for(i = 0; i < char_devs->dev_count; i++){
        char_devs->dev_info[i].devt = MKDEV(char_devs->major, char_devs->start_minor + i);
        // char_devs->dev_info[i].data = i;

        char_devs->dev_info[i].device = device_create(char_devs->class, 
                                            NULL, 
                                            char_devs->dev_info[i].devt, 
                                            &char_devs->dev_info[i],
                                            "%s%d", char_devs->name, i);
        if(IS_ERR(char_devs->dev_info[i].device)){
            char_devs->dev_info[i].devt = 0;
            ret = PTR_ERR(char_devs->dev_info[i].device);
            goto FAIL_DEVICE;
        }
    }

    return 0;

// 错误回滚处理
FAIL_DEVICE:
    for(i = 0; i < char_devs->dev_count; i++){
        if(!char_devs->dev_info[i].devt)
            break;
        device_destroy(char_devs->class, char_devs->dev_info[i].devt);    
    }
    class_destroy(char_devs->class);
FAIL_CLASS:
    cdev_del(&char_devs->cdev);
FAIL_CDEV:
    unregister_chrdev_region(char_devs->start_devt, char_devs->dev_count);
FAIL_REGISTER:
    kfree(char_devs->dev_info);
FAIL_MALLOC:
    return ret;
}

void Devs_DeInit(struct chr_devs * char_devs){
    uint32_t i = 0;

    for(i = 0; i < char_devs->dev_count; i++){
        if(!char_devs->dev_info[i].devt)
            break;
        device_destroy(char_devs->class, char_devs->dev_info[i].devt);    
    }
    class_destroy(char_devs->class);
    cdev_del(&char_devs->cdev);
    unregister_chrdev_region(char_devs->start_devt, char_devs->dev_count);
    kfree(char_devs->dev_info);
}

int InputDev_Init(struct device_info * dev, char * dev_name, 
                    uint32_t * events, uint16_t ev_count, uint32_t code){
    int ret;
    uint16_t i;

    dev->input_dev = input_allocate_device();
    if(!dev->input_dev){
        ret = -ENOMEM;
        return ret;
    }
    
    dev->input_dev->name = dev_name;
    dev->input_code = code;
    __set_bit(dev->input_code, dev->input_dev->keybit); /*设置产生哪些按键值 */
    for(i = 0; i < ev_count; i++){
        __set_bit(events[i], dev->input_dev->evbit); 
    }

    ret = input_register_device(dev->input_dev);
    if(ret < 0){
        input_free_device(dev->input_dev);
        return ret;
    }

    return 0;
}

void InputDev_DeInit(struct device_info * dev){
    input_unregister_device(dev->input_dev);
    input_free_device(dev->input_dev);
}
