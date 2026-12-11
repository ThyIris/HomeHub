#ifndef __SPI_H
#define __SPI_H

#include <linux/spi/spi.h>

#include "devs_init.h"

#define USE_SPI_BY_BASED_API 1

int SPI_Write(struct spi_device *spi_client, uint8_t reg, uint8_t *data, uint16_t count);
int SPI_WriteByte(struct spi_device *spi_client, uint8_t reg, uint8_t data);
int SPI_Read(struct spi_device *spi_client, uint8_t reg, uint8_t *data, uint16_t count);
int SPI_ReadByte(struct spi_device *spi_client, uint8_t reg);

#endif // !__SPI_H

