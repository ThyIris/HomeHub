#include "iic.h"

int IIC_Write(struct i2c_client *client, uint16_t reg, uint8_t *data, uint16_t count){
    uint8_t buff[count + 2];
    int ret;

    struct i2c_msg msgs = {
        .addr = client->addr,
        .flags = 0,
        .len = count+2,
        .buf = buff
    };

    buff[0] = (reg >> 8) & 0xFF;
    buff[1] = reg & 0xFF;
    memcpy(&buff[2], data, count);

    ret = i2c_transfer(client->adapter, &msgs, 1);
    if(ret != 1)
        return -EPERM;

    return 0;
}

int IIC_WriteByte(struct i2c_client *client, uint16_t reg, uint8_t data){
    return IIC_Write(client, reg, &data, 1);
}

int IIC_Read(struct i2c_client *client, uint16_t reg, uint8_t *data, uint16_t count){
    int ret;
    uint8_t buff[2];

    struct i2c_msg msgs[2] = {
        [0] = {
            .addr = client->addr,
            .flags = 0,
            .len = 2,
            .buf = NULL
        },
        [1] = {
            .addr = client->addr,
            .flags = I2C_M_RD,
            .len = count,
            .buf = data
        }
    };

    buff[0] = (reg >> 8) & 0xFF;
    buff[1] = reg & 0xFF;
    msgs[0].buf = buff;

    ret = i2c_transfer(client->adapter, msgs, 2);
    if(ret != 2)
        return -EPERM;

    return 0;
}

int IIC_ReadByte(struct i2c_client *client, uint16_t reg){
    uint8_t data;
    IIC_Read(client, reg, &data, 1);
    return data;
}