#include <linux/timer.h>

#include "file_ops.h"
#include "devs_init.h"
#include "icm20608.h"

extern struct chr_devs Char_Devs;

// Open操作，存储次设备相关信息到filp中，让后续的文件操作能够区分此次文件进程操作的子设备
static int CharDev_Open(struct inode *inode, struct file *filp){
    int minor = iminor(inode);
    filp->private_data = &Char_Devs.dev_info[minor - Char_Devs.start_minor];

    return 0;
}

static ssize_t CharDev_Read(struct file *filp, char __user *buf, size_t count, loff_t *ppos){
    struct device_info *dev_info = filp->private_data;
    int ret;
    struct icm20608_data icm_data;
    
    ret = ICM20608_ReadData(dev_info[0].regmap, &icm_data);
    if(ret < 0)
        return -EPERM;

    if(count > 7*sizeof(float)){
        ret = copy_to_user(buf, &icm_data, sizeof(icm_data));
        return sizeof(icm_data) - ret;
    }
    else{
        ret = copy_to_user(buf, &icm_data, count);
        return count - ret;
    }
}

// Close
static int CharDev_Release(struct inode *inode, struct file *filp){
    return 0;
}

void FileOps_Init(struct file_operations * f_ops){
    f_ops->owner            = THIS_MODULE;
    f_ops->open             = CharDev_Open;
    f_ops->release          = CharDev_Release;
    f_ops->read             = CharDev_Read;
}