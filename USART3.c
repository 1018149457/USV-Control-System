#include "stm32f4xx.h"
#include "USART3.h"

#include <stdio.h>
#include <stdarg.h> 

#define USART3_RX_Buffer_Length 16


// ********************************************************
// *  Global Variables-----------------------------------*/

u8 USART3_RX_Buffer[USART3_RX_Buffer_Length]={0};
u8 USART3_RX_Cnt=0;


void USART3_Init(uint32_t baudrate) {
  
	// 使能GPIOD和USART3时钟
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOD, ENABLE);  // GPIOD时钟
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_USART3, ENABLE); // USART3时钟

    // 配置USART3引脚（PD8-TX, PD9-RX）
    GPIO_InitTypeDef GPIO_InitStructure;
	
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_8; // PD8, PD9
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF;          // 复用功能
    GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;        // 推挽输出
    GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_NOPULL;          // 上拉
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;     // 速度50MHz
    GPIO_Init(GPIOD, &GPIO_InitStructure);

	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN;
    GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_NOPULL;
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_9;
    GPIO_Init(GPIOD, &GPIO_InitStructure);
    // 将PD8和PD9映射到USART3
    GPIO_PinAFConfig(GPIOD, GPIO_PinSource8, GPIO_AF_USART3); // PD8-TX
    GPIO_PinAFConfig(GPIOD, GPIO_PinSource9, GPIO_AF_USART3); // PD9-RX
	
    // 配置USART3
    USART_InitTypeDef USART_InitStructure;
    USART_InitStructure.USART_BaudRate=baudrate;     // 波特率115200
    USART_InitStructure.USART_WordLength = USART_WordLength_8b; // 8位数据
    USART_InitStructure.USART_StopBits = USART_StopBits_1; // 1位停止位
    USART_InitStructure.USART_Parity = USART_Parity_No;   // 无校验
    USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None; // 无流控
    USART_InitStructure.USART_Mode = USART_Mode_Rx | USART_Mode_Tx; // 使能发送和接收
    USART_Init(USART3, &USART_InitStructure);
	
	NVIC_InitTypeDef NVIC_InitStructure; 
	NVIC_InitStructure.NVIC_IRQChannel = USART3_IRQn;
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;
	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 2;
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
	NVIC_Init(&NVIC_InitStructure);
    
	USART_ITConfig(USART3, USART_IT_RXNE, ENABLE);// 使能USART3
    USART_Cmd(USART3, ENABLE);
}
// 重定向printf函数到USART3
int fputc(int ch, FILE *f) {
    static uint8_t flag = 0;
    if(!flag) {
        USART_SendData(USART3, '!');  // 发送特殊字符标记
        while(USART_GetFlagStatus(USART3, USART_FLAG_TXE) == RESET);
        flag = 1;
    }
    USART_SendData(USART3, ch);
    while(USART_GetFlagStatus(USART3, USART_FLAG_TXE) == RESET);
    return ch;
}



//...................................................................................................

void USART3_SendByte(uint8_t Data)
{
	USART_SendData(USART3,Data);//发送字节
	while(USART_GetFlagStatus(USART3,USART_FLAG_TXE)==RESET);
}

void USART3_SendArray(uint8_t *Array, uint16_t Length)
{
    uint16_t i;
    for (i = 0; i < Length; i++)  // 发送数组
    {
        USART3_SendByte(Array[i]);
    }
}

char USART3_ReceiveData(void) {
    while (USART_GetFlagStatus(USART3, USART_FLAG_RXNE) == RESET) {} // 等待接收到数据
    return USART_ReceiveData(USART3); // 返回接收到的字符
}

void USART3_SendString(const char *str) {
    while (*str) {
        USART3_SendByte(*str++); // 逐个发送字符
    }
}

uint32_t Serial_Pow(uint32_t X, uint32_t Y)
{
    uint32_t Result = 1;
    while (Y--)
    {
        Result *= X;
    }
    return Result;
}

void USART3_SendNumber(uint32_t Number, uint8_t Length)
{
    uint8_t i;
    for (i = 0; i < Length; i++)
    {
       USART3_SendByte(Number / Serial_Pow(10, Length - i - 1) % 10 + '0');
    }
}
/**
  * @brief :串口发送数据
  * @param :
  *			@TxBuffer:发送数据首地址
  *			@Length:数据长度
  * @note  :无
  * @retval:无
  */
void drv_uart_tx_bytes( uint8_t* TxBuffer, uint8_t Length )
{
	while( Length-- )
	{
		while( RESET == USART_GetFlagStatus( USART3, USART_FLAG_TXE ));
		USART3->DR = *TxBuffer;
		TxBuffer++;
	}
}

/**
  * @brief :串口接收数据
  * @param :
  *			@RxBuffer:发送数据首地址
  * @note  :无
  * @retval:接收到的字节个数
  */
uint8_t drv_uart_rx_bytes( uint8_t* RxBuffer )
{
	uint8_t l_RxLength = 0;
	uint16_t l_UartRxTimOut = 0x7FFF;
	
	while( l_UartRxTimOut-- )			//等待查询串口数据
	{
		if( RESET != USART_GetFlagStatus( USART3, USART_FLAG_RXNE ))
		{
			*RxBuffer = (uint8_t)USART3->DR;
			RxBuffer++;
			l_RxLength++;
			l_UartRxTimOut = 0x7FFF;	//接收到一个字符，回复等待时间
		}
		if( 100 == l_RxLength )
		{
			break;		//不能超过100个字节
		}
	}
	
	return l_RxLength;					//等待超时，数据接收完成
}

// USART3发送原始数据
void USART3_SendHex(uint8_t *data, uint8_t len) 
{
    for (uint8_t i = 0; i < len; i++) 
	{
        while (!(USART3->SR & USART_FLAG_TXE));
        USART3->DR = data[i];
    }
}
void USART3_IRQHandler(void)
{
	unsigned char RxChar;
    if (USART_GetITStatus(USART3, USART_IT_RXNE) == SET)
    {
       USART_ClearITPendingBit(USART3, USART_IT_RXNE); //读取数据时自动清除该标志
    	/* Read one byte from the receive data register */
		RxChar = USART_ReceiveData(USART3);
		//USART3_PutChar(RxChar);		
		USART3_RX_Buffer[USART3_RX_Cnt++]=RxChar;
		//USATRT3_RX_Buffer[USATRT3_RX_Cnt++]=RxChar;
		if(USART3_RX_Cnt>=USART3_RX_Buffer_Length) USART3_RX_Cnt=0;
    }
	USART_ClearITPendingBit(USART3,USART_IT_ORE);	//溢出中断（ORE中断）	
}
