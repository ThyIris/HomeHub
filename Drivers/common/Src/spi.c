#include "spi.h"

#if USE_SPI_BY_BASED_API

int SPI_Write(struct spi_device *spi_client, uint8_t reg, uint8_t *data, uint16_t count){
    struct spi_message msg;
    struct spi_transfer transfer = {0}; // 初始化以防万一(让rx_buf为NULL)
    uint8_t *tx_buf;
    int ret;

    tx_buf = kmalloc(count + 1, GFP_KERNEL);
    if (!tx_buf) 
        return -ENOMEM;

    tx_buf[0] = reg & (~0x80);
    memcpy(&tx_buf[1], data, count);

    transfer.tx_buf = tx_buf;
    transfer.len = count + 1;

    spi_message_init(&msg);
    spi_message_add_tail(&transfer, &msg);

    ret = spi_sync(spi_client, &msg);
    
    kfree(tx_buf);
    return ret;
}

int SPI_Read(struct spi_device *spi_client, uint8_t reg, uint8_t *data, uint16_t count){
    struct spi_message msg;
    struct spi_transfer transfer[2] = {0}; // 初始化以防万一
    uint8_t *rx_buf;
    uint8_t *reg_addr;
    int ret;

    reg = reg | 0x80;
    reg_addr = kmalloc(count+1, GFP_KERNEL);
    if (!reg_addr) 
        return -ENOMEM;

    rx_buf = &reg_addr[1];

    reg_addr[0] = reg;

    transfer[0].tx_buf = reg_addr;
    transfer[0].len = 1;

    transfer[1].rx_buf = rx_buf;
    transfer[1].len = count;

    spi_message_init(&msg);
    spi_message_add_tail(&transfer[0], &msg);
    spi_message_add_tail(&transfer[1], &msg);

    ret = spi_sync(spi_client, &msg);
    if(ret >= 0)
        memcpy(data, rx_buf, count);
    
    kfree(reg_addr);
    return ret;
}

#else

int SPI_Write(struct spi_device *spi_client, uint8_t reg, uint8_t *data, uint16_t count){
    uint8_t *tx_buf;
    int ret;

    tx_buf = kmalloc(count + 1, GFP_KERNEL);
    if (!tx_buf) 
        return -ENOMEM;

    tx_buf[0] = reg & (~0x80);
    memcpy(&tx_buf[1], data, count);

    ret = spi_write(spi_client, tx_buf, count + 1);

    kfree(tx_buf);

    return ret;
}

int SPI_Read(struct spi_device *spi_client, uint8_t reg, uint8_t *data, uint16_t count){
    reg = reg | 0x80;

    return spi_write_then_read(spi_client, &reg, 1, data, count);
}

#endif

int SPI_WriteByte(struct spi_device *spi_client, uint8_t reg, uint8_t data){
    uint8_t dat = data;
    return SPI_Write(spi_client, reg, &dat, 1);
}

int SPI_ReadByte(struct spi_device *spi_client, uint8_t reg){
    int ret;
    uint8_t data;
    ret = SPI_Read(spi_client, reg, &data, 1);
    if(ret < 0)
        return ret;
    return data;
}