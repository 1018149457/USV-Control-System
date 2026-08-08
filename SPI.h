#ifndef __SPI_H__
#define __SPI_H__

#include "stm32f4xx.h"                  // Device header

void SPI2_Init(void);
void SPI2_SetSpeed(u8 SPI_DivideFrequency);
u8 SPI2_ReadWriteByte(u8 TxData);

#endif
