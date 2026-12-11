#include <linux/module.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <linux/uaccess.h>
#include <linux/device.h>
#include <linux/io.h>
#include <linux/of.h>
#include <linux/gpio/consumer.h>
#include <linux/of_irq.h>
#include <linux/timer.h>
#include <linux/ioctl.h>
#include <linux/input.h>
#include <linux/interrupt.h>
#include <linux/platform_device.h>
#include <linux/i2c.h>
#include <linux/spi/spi.h>
#include <linux/regmap.h>
#include <linux/iio/iio.h>
#include <linux/completion.h>
#include <linux/timekeeping.h>
#include <linux/mutex.h>
#include <linux/iio/trigger.h>
#include <linux/iio/triggered_buffer.h>
#include <linux/iio/trigger_consumer.h>
#include <linux/iio/events.h>
#include <linux/math64.h>
#include <linux/serdev.h>
#include <linux/wait.h>
#include <linux/poll.h>
// #include <linux/iio/sysfs.h>

#define BUFF_SIZE       256

#define ASPPRO_IOC_MAGIC            'x'

#define CMD_SEND_COMMAND            _IOW(ASPPRO_IOC_MAGIC, 3, unsigned long)

static const u16 crc16_ccitt_false_table[256] = {
    0x0000, 0x1021, 0x2042, 0x3063, 0x4084, 0x50A5, 0x60C6, 0x70E7,
    0x8108, 0x9129, 0xA14A, 0xB16B, 0xC18C, 0xD1AD, 0xE1CE, 0xF1EF,
    0x1231, 0x0210, 0x3273, 0x2252, 0x52B5, 0x4294, 0x72F7, 0x62D6,
    0x9339, 0x8318, 0xB37B, 0xA35A, 0xD3BD, 0xC39C, 0xF3FF, 0xE3DE,
    0x2462, 0x3443, 0x0420, 0x1401, 0x64E6, 0x74C7, 0x44A4, 0x5485,
    0xA56A, 0xB54B, 0x8528, 0x9509, 0xE5EE, 0xF5CF, 0xC5AC, 0xD58D,
    0x3653, 0x2672, 0x1611, 0x0630, 0x76D7, 0x66F6, 0x5695, 0x46B4,
    0xB75B, 0xA77A, 0x9719, 0x8738, 0xF7DF, 0xE7FE, 0xD79D, 0xC7BC,
    0x48C4, 0x58E5, 0x6886, 0x78A7, 0x0840, 0x1861, 0x2802, 0x3823,
    0xC9CC, 0xD9ED, 0xE98E, 0xF9AF, 0x8948, 0x9969, 0xA90A, 0xB92B,
    0x5AF5, 0x4AD4, 0x7AB7, 0x6A96, 0x1A71, 0x0A50, 0x3A33, 0x2A12,
    0xDBFD, 0xCBDC, 0xFBBF, 0xEB9E, 0x9B79, 0x8B58, 0xBB3B, 0xAB1A,
    0x6CA6, 0x7C87, 0x4CE4, 0x5CC5, 0x2C22, 0x3C03, 0x0C60, 0x1C41,
    0xEDAE, 0xFD8F, 0xCDEC, 0xDDCD, 0xAD2A, 0xBD0B, 0x8D68, 0x9D49,
    0x7E97, 0x6EB6, 0x5ED5, 0x4EF4, 0x3E13, 0x2E32, 0x1E51, 0x0E70,
    0xFF9F, 0xEFBE, 0xDFDD, 0xCFFC, 0xBF1B, 0xAF3A, 0x9F59, 0x8F78,
    0x9188, 0x81A9, 0xB1CA, 0xA1EB, 0xD10C, 0xC12D, 0xF14E, 0xE16F,
    0x1080, 0x00A1, 0x30C2, 0x20E3, 0x5004, 0x4025, 0x7046, 0x6067,
    0x83B9, 0x9398, 0xA3FB, 0xB3DA, 0xC33D, 0xD31C, 0xE37F, 0xF35E,
    0x02B1, 0x1290, 0x22F3, 0x32D2, 0x4235, 0x5214, 0x6277, 0x7256,
    0xB5EA, 0xA5CB, 0x95A8, 0x8589, 0xF56E, 0xE54F, 0xD52C, 0xC50D,
    0x34E2, 0x24C3, 0x14A0, 0x0481, 0x7466, 0x6447, 0x5424, 0x4405,
    0xA7DB, 0xB7FA, 0x8799, 0x97B8, 0xE75F, 0xF77E, 0xC71D, 0xD73C,
    0x26D3, 0x36F2, 0x0691, 0x16B0, 0x6657, 0x7676, 0x4615, 0x5634,
    0xD94C, 0xC96D, 0xF90E, 0xE92F, 0x99C8, 0x89E9, 0xB98A, 0xA9AB,
    0x5844, 0x4865, 0x7806, 0x6827, 0x18C0, 0x08E1, 0x3882, 0x28A3,
    0xCB7D, 0xDB5C, 0xEB3F, 0xFB1E, 0x8BF9, 0x9BD8, 0xABBB, 0xBB9A,
    0x4A75, 0x5A54, 0x6A37, 0x7A16, 0x0AF1, 0x1AD0, 0x2AB3, 0x3A92,
    0xFD2E, 0xED0F, 0xDD6C, 0xCD4D, 0xBDAA, 0xAD8B, 0x9DE8, 0x8DC9,
    0x7C26, 0x6C07, 0x5C64, 0x4C45, 0x3CA2, 0x2C83, 0x1CE0, 0x0CC1,
    0xEF1F, 0xFF3E, 0xCF5D, 0xDF7C, 0xAF9B, 0xBFBA, 0x8FD9, 0x9FF8,
    0x6E17, 0x7E36, 0x4E55, 0x5E74, 0x2E93, 0x3EB2, 0x0ED1, 0x1EF0,
};

static u16 asppro_crc16_ccitt_false(const u8 *data, size_t len)
{
    u16 crc = 0xFFFF;
    size_t i;

    for (i = 0; i < len; i++)
        crc = (crc << 8) ^ crc16_ccitt_false_table[((crc >> 8) ^ data[i]) & 0xFF];

    return crc;
}

typedef struct {
    dev_t devt;
    struct cdev cdev;
    struct mutex lock;
    struct wait_queue_head wait_queue_head;
    struct fasync_struct * fapp;
    struct serdev_device *serdev;
    struct class *class;
    struct device *device;
    uint8_t rxbuf[BUFF_SIZE];
    size_t count;
    int waterflow;
    enum {WAIT=0, PREPARE1, PREPARE2, PREPARE3, COUNT1, COUNT2, START, DONE} status;
} ASPPRO_Data_t;

static size_t ASPPRO_ReceiveBuf(struct serdev_device *serdev, const u8 *buf, size_t size) {
    size_t i;
    ASPPRO_Data_t *asppro_data = serdev_device_get_drvdata(serdev);
    
    // printk("receivebuf get: %d\r\n", size);
    // for (i = 0; i < size && i < 16; i++)
    //     printk(" %02X", buf[i]);
    // printk("\n");

    mutex_lock(&asppro_data->lock);

    for(i = 0; i < size; i++){
        switch(asppro_data->status){
            case WAIT:{
                if(buf[i] == 0x71){
                    asppro_data->status++;
                    asppro_data->waterflow = 0;
                    asppro_data->count = 0;
                    asppro_data->rxbuf[asppro_data->waterflow++] = buf[i];
                }

                break;
            }
            case PREPARE1:{
                if(buf[i] == 0xB3){
                    asppro_data->status++;
                    asppro_data->rxbuf[asppro_data->waterflow++] = buf[i];
                }
                else{
                    if(buf[i] == 0x71){
                        asppro_data->status = PREPARE1;
                        asppro_data->rxbuf[0] = buf[i];
                        asppro_data->waterflow = 1;
                    }
                    else{
                        asppro_data->status = WAIT;
                        asppro_data->waterflow = 0;
                    }
                }
                break;
            }
            case PREPARE2:{
                if(buf[i] == 0x74){
                    asppro_data->status++;
                    asppro_data->rxbuf[asppro_data->waterflow++] = buf[i];
                }
                else{
                    if(buf[i] == 0x71){
                        asppro_data->status = PREPARE1;
                        asppro_data->rxbuf[0] = buf[i];
                        asppro_data->waterflow = 1;
                    }
                    else{
                        asppro_data->status = WAIT;
                        asppro_data->waterflow = 0;
                    }
                }break;
            }
            case PREPARE3:{
                if(buf[i] == 0x86) {
                    asppro_data->status++;
                    asppro_data->rxbuf[asppro_data->waterflow++] = buf[i];
                }
                else{
                    if(buf[i] == 0x71){
                        asppro_data->status = PREPARE1;
                        asppro_data->rxbuf[0] = buf[i];
                        asppro_data->waterflow = 1;
                    }
                    else{
                        asppro_data->status = WAIT;
                        asppro_data->waterflow = 0;
                    }
                }
                break;
            }
            case COUNT1:{
                asppro_data->status++;
                asppro_data->count = buf[i];
                asppro_data->rxbuf[asppro_data->waterflow++] = buf[i];
                break;
            }
            case COUNT2:{
                asppro_data->count |= buf[i] << 8;
                asppro_data->rxbuf[asppro_data->waterflow++] = buf[i];
                if(asppro_data->count > 2 && asppro_data->count + 6 <= BUFF_SIZE)
                    asppro_data->status++;
                else {
                    asppro_data->status = WAIT;
                    asppro_data->waterflow = 0;
                    asppro_data->count = 0;
                }
                break;
            }
            case START:{
                asppro_data->rxbuf[asppro_data->waterflow++] = buf[i];
                if(asppro_data->waterflow >= asppro_data->count+6){
                    asppro_data->status = DONE;

                    mutex_unlock(&asppro_data->lock);  // 先解锁再唤醒
                    wake_up_interruptible(&asppro_data->wait_queue_head);
                    kill_fasync(&asppro_data->fapp, SIGIO, POLL_IN);

                    return size;
                }

                break;
            }
            default:{
                if (buf[i] == 0x71) {
                    asppro_data->status = PREPARE1;
                    asppro_data->waterflow = 0;
                    asppro_data->count = 0;
                    asppro_data->rxbuf[asppro_data->waterflow++] = buf[i];
                }

                break;
            }
        }
    }

    mutex_unlock(&asppro_data->lock);

    if(asppro_data->status == DONE){
        wake_up_interruptible(&asppro_data->wait_queue_head);
        kill_fasync(&asppro_data->fapp, SIGIO, POLL_IN);
    }

    return i;
}

static const struct serdev_device_ops asppro_serdev_ops = {
	.receive_buf = ASPPRO_ReceiveBuf,
	.write_wakeup = serdev_device_write_wakeup,
};

// Open操作，存储次设备相关信息到filp中，让后续的文件操作能够区分此次文件进程操作的子设备
static int ASPPRO_Open(struct inode *inode, struct file *filp){
    ASPPRO_Data_t *asppro_data = container_of(inode->i_cdev, ASPPRO_Data_t, cdev);

    filp->private_data = asppro_data;

    return 0;
}

static ssize_t ASPPRO_Write(struct file *filp, const char __user *buf, size_t count, loff_t *ppos){
    ASPPRO_Data_t *asppro_data = filp->private_data;
    uint8_t ch[BUFF_SIZE];
    ssize_t ret, len=0;
    uint16_t crc;

    if(count > BUFF_SIZE - 8 || count == 0){
        return -EINVAL;
    }

    ret = __copy_from_user(&ch[6], buf, count);
    if(ret)
        return -EFAULT;

    ch[0] = 0x71;
    ch[1] = 0xB3;
    ch[2] = 0x74;
    ch[3] = 0x86;
    ch[4] = (count + 2) & 0xFF;
    ch[5] = ((count + 2) >> 8) & 0xFF;

    crc = asppro_crc16_ccitt_false(ch, count+6);
    ch[6+count] = crc & 0xFF;
    ch[6+count+1] = crc >> 8;

    while(len < count+8){
        ret = serdev_device_write(asppro_data->serdev, &ch[len], count+8-len, msecs_to_jiffies(500));
        if(ret < 0)
            return ret;
        else if (ret == 0)
            return -EAGAIN;

        len += ret;
    }

    return count;
}

static ssize_t ASPPRO_Read(struct file *filp, char __user *buf, size_t count, loff_t *ppos){
    ASPPRO_Data_t *asppro_data = filp->private_data;
    ssize_t len;
    int ret;
    uint16_t crc;
    uint8_t ch[BUFF_SIZE];
    // int i;
    
    // printk("receivebuf get: %d\r\n", asppro_data->count);
    // for (i = 0; i < asppro_data->count+6; i++)
    //     printk(" %02X", asppro_data->rxbuf[i]);
    // printk("\n");

    if(filp->f_flags & O_NONBLOCK) {
        if (!mutex_trylock(&asppro_data->lock))
            return -EAGAIN;

        if(asppro_data->status != DONE){
            mutex_unlock(&asppro_data->lock);
            return -EAGAIN;
        }
    }
    else {
        while(1){
            ret = wait_event_interruptible(asppro_data->wait_queue_head, asppro_data->status == DONE);
            if(ret < 0) {
                return ret;
            }

            ret = mutex_lock_interruptible(&asppro_data->lock);
            if(ret < 0)
                return ret;
                
            if(asppro_data->status != DONE){
                mutex_unlock(&asppro_data->lock);
                continue;
            }

            break;
        }
    }

    if(asppro_data->count <= 2){
        asppro_data->status = WAIT;
        asppro_data->count = 0;
        asppro_data->waterflow = 0;
        mutex_unlock(&asppro_data->lock);
        return -EBADMSG;
    }
    
    crc = asppro_crc16_ccitt_false(asppro_data->rxbuf, asppro_data->count + 6 - 2);
    if(crc != (asppro_data->rxbuf[asppro_data->count+6-2] | (asppro_data->rxbuf[asppro_data->count+6-1] << 8))){
        asppro_data->status = WAIT;
        asppro_data->count = 0;
        asppro_data->waterflow = 0;
        mutex_unlock(&asppro_data->lock);
        return -EBADMSG;
    }

    len = min(asppro_data->count-2, count);
    memcpy(ch, &asppro_data->rxbuf[6], len);

    asppro_data->status = WAIT;
    asppro_data->count = 0;
    asppro_data->waterflow = 0;

    mutex_unlock(&asppro_data->lock);

    ret = __copy_to_user(buf, ch, len);
    if(ret){
        return -EFAULT;
    }

    return len;
}

static long ASPPRO_Ioctl(struct file * filp, unsigned int cmd, unsigned long arg){
    ASPPRO_Data_t *asppro_data = filp->private_data;
    unsigned int count = sizeof(cmd);
    uint8_t ch[BUFF_SIZE];
    uint16_t crc;
    ssize_t ret, len=0;

    switch(cmd){
        case CMD_SEND_COMMAND:{ 
            memcpy(&ch[6], &arg, count);

            ch[0] = 0x71;
            ch[1] = 0xB3;
            ch[2] = 0x74;
            ch[3] = 0x86;
            ch[4] = (count + 2) & 0xFF;
            ch[5] = ((count + 2) >> 8) & 0xFF;

            crc = asppro_crc16_ccitt_false(ch, count+6);
            ch[6+count] = crc & 0xFF;
            ch[6+count+1] = crc >> 8;

            while(len < count+8){
                ret = serdev_device_write(asppro_data->serdev, &ch[len], count+8-len, msecs_to_jiffies(500));
                if(ret < 0)
                    return ret;
                else if (ret == 0)
                    return -EAGAIN;

                len += ret;
            }

            break;
        }
        default:{
            return -EINVAL;
        }
    }

    return 0;
}

static unsigned int ASPPRO_Poll(struct file *filp, struct poll_table_struct *wait){
    ASPPRO_Data_t *asppro_data = filp->private_data;
    unsigned int mask = 0;
	
	poll_wait(filp, &asppro_data->wait_queue_head, wait);      /*  加入到poll的等待队列中，一定要写在前面  */
	if(asppro_data->status == DONE){
		mask |= POLLIN | POLLRDNORM;
	}

	return mask;
}

static int ASPPRO_Fasync(int fd, struct file *filp, int on) {
    ASPPRO_Data_t *asppro_data = filp->private_data;
    int ret;
    bool pending;

    ret = fasync_helper(fd, filp, on, &asppro_data->fapp);
    if(ret < 0){
        return ret;
    }

    mutex_lock(&asppro_data->lock);
    pending = (asppro_data->status == DONE);
    mutex_unlock(&asppro_data->lock);

    if(pending && on){
        kill_fasync(&asppro_data->fapp, SIGIO, POLL_IN);
    }

    return 0;
}

// Close
static int ASPPRO_Release(struct inode *inode, struct file *filp){
    ASPPRO_Data_t *asppro_data = filp->private_data;

    return fasync_helper(-1, filp, 0, &asppro_data->fapp);
}

static const struct file_operations f_ops = {
    .owner = THIS_MODULE,
    .open = ASPPRO_Open,
    .release = ASPPRO_Release,
    .read = ASPPRO_Read,
    .write = ASPPRO_Write,
    .unlocked_ioctl = ASPPRO_Ioctl,
    .poll = ASPPRO_Poll,
    .fasync = ASPPRO_Fasync,
};

static int ASPPRO_Probe(struct serdev_device *serdev){
    int ret = -1;
    ASPPRO_Data_t *asppro_data;

    asppro_data = devm_kzalloc(&serdev->dev, sizeof(ASPPRO_Data_t), GFP_KERNEL);
    if (!asppro_data) {
        ret = -ENOMEM;
        goto fail_init;
    }

    serdev_device_set_drvdata(serdev, asppro_data);
    asppro_data->serdev = serdev;
    
    mutex_init(&asppro_data->lock);
    init_waitqueue_head(&asppro_data->wait_queue_head);

    serdev_device_set_client_ops(serdev, &asppro_serdev_ops);
    ret = devm_serdev_device_open(&serdev->dev, serdev);
	if (ret)
		 goto fail_init;

    serdev_device_set_baudrate(serdev, 9600);
	serdev_device_set_flow_control(serdev, false);

    ret = serdev_device_set_parity(serdev, SERDEV_PARITY_NONE);
	if (ret)
		 goto fail_init;

    ret = alloc_chrdev_region(&asppro_data->devt, 0, 1, "asppro-lqf");
    if (ret)
		 goto fail_init;

    // cdev注册进内核
    cdev_init(&asppro_data->cdev, &f_ops);
    ret = cdev_add(&asppro_data->cdev, asppro_data->devt, 1);
    if(ret < 0){
        goto fail_add;
    }

    asppro_data->class = class_create("asppro-lqf");
    if(IS_ERR(asppro_data->class)){
        ret = PTR_ERR(asppro_data->class);
        goto fail_class;
    }

    asppro_data->device = device_create(asppro_data->class, &serdev->dev, asppro_data->devt, asppro_data, "asppro");
    if(IS_ERR(asppro_data->device)){
        ret = PTR_ERR(asppro_data->device);
        goto fail_device;
    }

    return 0;

fail_device:
    class_destroy(asppro_data->class);
fail_class:
    cdev_del(&asppro_data->cdev);
fail_add:
    unregister_chrdev_region(asppro_data->devt, 1);
fail_init:
    return ret;
}


static void	ASPPRO_Remove(struct serdev_device *serdev){
    ASPPRO_Data_t *asppro_data = serdev_device_get_drvdata(serdev);

    device_destroy(asppro_data->class, asppro_data->devt);
    class_destroy(asppro_data->class);
    cdev_del(&asppro_data->cdev);
    unregister_chrdev_region(asppro_data->devt, 1);
}

/*******************************************************************************************/

// static struct spi_device_id Old_IdTable[] = {
//     { "lqf,asppro", 0 },
//     // { "icm20608", 0 },
//     { /* Sentinel */ }
// };

static struct of_device_id	MatchTable[] = {
    { .compatible = "lqf,asppro" },
    { /* Sentinel */ }
};

static struct serdev_device_driver asppro_driver = {
	.driver = {
		.name = "asppro",
        .owner = THIS_MODULE,
		.of_match_table = of_match_ptr(MatchTable),
	},
	.probe = ASPPRO_Probe,
    .remove = ASPPRO_Remove
};

// static struct platform_driver * const drivers[] = {
// 	&DTH11_Driver
// };

// 设备注册函数
module_serdev_device_driver(asppro_driver);

// module_init(MulChrdev_Init);
// module_exit(MulChrdev_Exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("lqf");
MODULE_DEVICE_TABLE(of, MatchTable);
MODULE_DESCRIPTION("ASPPRO Driver");