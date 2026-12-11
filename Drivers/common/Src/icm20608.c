#include "icm20608.h"

int ICM20608_Init(struct regmap *map){
    unsigned int value = 0;
    regmap_write(map, ICM20_PWR_MGMT_1, 0x80);
    mdelay(50);
    regmap_write(map, ICM20_PWR_MGMT_1, 0x01);
    mdelay(50);
    regmap_read(map, ICM20_PWR_MGMT_1, &value);
    printk("ICM20608 ID = %#X\r\n", value);
    regmap_read(map, ICM20_WHO_AM_I, &value);
    printk("ICM20608 ID = %#X\r\n", value);

    regmap_write(map, ICM20_SMPLRT_DIV, 0x00); 
    regmap_write(map, ICM20_GYRO_CONFIG, 0x18); 
    regmap_write(map, ICM20_ACCEL_CONFIG, 0x18); 
    regmap_write(map, ICM20_CONFIG, 0x04); 
    regmap_write(map, ICM20_ACCEL_CONFIG2, 0x04);
    regmap_write(map, ICM20_PWR_MGMT_2, 0x00); 
    regmap_write(map, ICM20_LP_MODE_CFG, 0x00); 
    regmap_write(map, ICM20_FIFO_EN, 0x00); 

    return 0;
}

int ICM20608_ReadData(struct regmap *map, struct icm20608_data *icm20608_data){
    unsigned char data[14] = {0};
    int ret;
    ret = regmap_bulk_read(map, ICM20_ACCEL_XOUT_H, data, 14);
    if(ret < 0){
        return ret;
    }
    icm20608_data->accel_x_adc = (signed short)((data[0] << 8) | data[1]);
    icm20608_data->accel_y_adc = (signed short)((data[2] << 8) | data[3]);
    icm20608_data->accel_z_adc = (signed short)((data[4] << 8) | data[5]);
    icm20608_data->temp_adc = (signed short)((data[6] << 8) | data[7]);
    icm20608_data->gyro_x_adc = (signed short)((data[8] << 8) | data[9]);
    icm20608_data->gyro_y_adc = (signed short)((data[10] << 8) | data[11]);
    icm20608_data->gyro_z_adc = (signed short)((data[12] << 8) | data[13]);

    return 0;
}