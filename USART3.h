#ifndef __USART3_H
#define __USART3_H

#include "stm32f4xx.h"

void USART3_Init(uint32_t baudrate);                    //初始化USART3
void USART3_SendString(const char *str);                //发送字符串
void USART3_SendArray(uint8_t *Array, uint16_t Length); //发送数组
void USART3_SendNumber(uint32_t Number, uint8_t Length);//发送数字
void USART3_SendByte(uint8_t Byte);                     //发送字节
void USART3_SendHex(uint8_t *data, uint8_t len);
void USART3_IRQHandler(void);                           //中断接收
void drv_uart_tx_bytes( uint8_t* TxBuffer, uint8_t Length );
int _write(int fd, char* ptr, int len);                 //重定义
char USART3_ReceiveData(void);                          //等待接收到数据
uint32_t Serial_Pow(uint32_t X, uint32_t Y);
uint8_t USART3_GetRxFlag(void);
uint8_t USART3_GetRxData(void);
#endif
