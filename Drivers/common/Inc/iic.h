#ifndef __IIC_H
#define __IIC_H

#include <linux/i2c.h>

#include "devs_init.h"

int IIC_Write(struct i2c_client *client, uint16_t reg, uint8_t *data, uint16_t count);
int IIC_WriteByte(struct i2c_client *client, uint16_t reg, uint8_t data);
int IIC_Read(struct i2c_client *client, uint16_t reg, uint8_t *data, uint16_t count);
int IIC_ReadByte(struct i2c_client *client, uint16_t reg);

#endif // !__IIC_H
