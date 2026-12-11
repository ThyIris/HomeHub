#include "ap3216c.h"

int AP3216C_Init(struct i2c_client * client){
    uint8_t val;
    int ret;

    val = 0x04;
    ret = IIC_WriteByte(client, AP3216C_SYSTEMCONG, val);
    if(ret < 0)
        return ret;

    mdelay(20);

    val = 0x03;
    ret = IIC_WriteByte(client, AP3216C_SYSTEMCONG, val);
    if(ret < 0)
        return ret;

    val = IIC_ReadByte(client, AP3216C_SYSTEMCONG);
    
    if(val != 0x03){
        printk("Read:%d  Err!!\r\n", val);
        return -EIO;
    }
    else
        printk("Read:%d\r\n", val);

    return 0;
}

int AP3216C_ReadData(struct i2c_client * client, uint16_t *ir_als_ps, uint16_t count){
    uint8_t data[6];
    uint16_t read_cnt = 0;
    uint16_t i;

    for(i = 0; i < 6; i++) {
        data[i] = IIC_ReadByte(client, AP3216C_IRDATALOW + i); 
    }

    if(data[0] & 0X80) /* IR_OF 位为 1,则数据无效 */
        ir_als_ps[0] = 0; 
    else /* 读取 IR 传感器的数据 */
        ir_als_ps[0] = ((unsigned short)data[1] << 2) | (data[0] & 0X03); 

    if(++read_cnt == count / 2)
        return ++read_cnt * 2;

    ir_als_ps[1] = ((unsigned short)data[3] << 8) | data[2];/* ALS 数据 */ 
    if(++read_cnt == count / 2)
        return ++read_cnt * 2;
    
    if(data[4] & 0x40) /* IR_OF 位为 1,则数据无效 */
        ir_als_ps[2] = 0; 
    else /* 读取 PS 传感器的数据 */
        ir_als_ps[2] = ((unsigned short)(data[5] & 0X3F) << 4) | (data[4] & 0X0F);
    
    return ++read_cnt * 2;
}