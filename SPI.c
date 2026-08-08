#include "stm32f4xx.h"                  // Device header
#include "SPI.h"

/**
  * @brief :SPI初始化(硬件)
  * @param :无
  * @note  :无
  * @retval:无
  */ 
void SPI2_Init( void )
{
	GPIO_InitTypeDef	SpiGpioInitStructer;
	SPI_InitTypeDef		SpiInitStructer;
	
	/** SPI引脚配置 */
	RCC_AHB1PeriphClockCmd( RCC_AHB1Periph_GPIOB, ENABLE );	//打开端口时钟
	RCC_APB1PeriphClockCmd( RCC_APB1Periph_SPI2,ENABLE);
	//SCK MOSI MISO 配置为复用
	SpiGpioInitStructer.GPIO_Speed = GPIO_Speed_50MHz;
	SpiGpioInitStructer.GPIO_Mode = GPIO_Mode_AF;          // 复用功能
    SpiGpioInitStructer.GPIO_OType = GPIO_OType_PP;
	SpiGpioInitStructer.GPIO_PuPd = GPIO_PuPd_NOPULL;	// 推挽输出
	SpiGpioInitStructer.GPIO_Pin = GPIO_Pin_13|GPIO_Pin_14|GPIO_Pin_15;;
	
	GPIO_Init(GPIOB, &SpiGpioInitStructer );		//初始化SCK
	GPIO_SetBits(GPIOB,GPIO_Pin_13|GPIO_Pin_14|GPIO_Pin_15);    //上拉
	
	GPIO_PinAFConfig(GPIOB, GPIO_PinSource13, GPIO_AF_SPI2);
    GPIO_PinAFConfig(GPIOB, GPIO_PinSource14, GPIO_AF_SPI2);
    GPIO_PinAFConfig(GPIOB, GPIO_PinSource15, GPIO_AF_SPI2);
	 //SPI2在APB1上，打开相应SPI时钟
	
	SpiInitStructer.SPI_Direction = SPI_Direction_2Lines_FullDuplex;	//双线全双工
	SpiInitStructer.SPI_Mode = SPI_Mode_Master;												//主机模式
	SpiInitStructer.SPI_CPOL = SPI_CPOL_Low;													//空闲状态为低电平 
	SpiInitStructer.SPI_CPHA = SPI_CPHA_1Edge; // 在时钟的第一个边沿采样                    // CPHA=0，
	SpiInitStructer.SPI_DataSize = SPI_DataSize_8b;										//8位数据
	SpiInitStructer.SPI_NSS = SPI_NSS_Soft;														//从机软件管理
	SpiInitStructer.SPI_BaudRatePrescaler = SPI_BaudRatePrescaler_16;	//8分频
	SpiInitStructer.SPI_FirstBit = SPI_FirstBit_MSB;									//最高位先发送
	SpiInitStructer.SPI_CRCPolynomial = 7;														//CRC多项式,默认不使用SPI自带CRC	 
	
	SPI_Init( SPI2, &SpiInitStructer );
	SPI_Cmd( SPI2, ENABLE );
	SPI2_ReadWriteByte(0xFF);   //启动传输
	
}
//SPI_DivideFrequency_2    2分频：  18HMz
//SPI_DivideFrequency_4    4分频：  9HMz
//SPI_DivideFrequency_8    8分频：  4.5HMz
//SPI_DivideFrequency_16   16分频：  2.25HMz

void SPI2_SetSpeed(u8 SPI_DivideFrequency)
{
	SPI2->CR1&=0XFFC7;
	SPI2->CR1|=SPI_DivideFrequency;
}

//SPI读写一个字节
//TxData:要写入的字节
//返回值：读取到的字节
u8 SPI2_ReadWriteByte(u8 TxData)
{
	u8 TxWait = 0;
	u8 RxWait = 0;
	
	//等待发送缓存为空
	while(SPI_I2S_GetFlagStatus(SPI2,SPI_I2S_FLAG_TXE) == RESET)
	{
		TxWait++;
		if(TxWait>250)         //等待时间过长则放弃本次读写
		return 0;
	}
	
	SPI_I2S_SendData(SPI2,TxData);//SPI写一个字节
	
	while(SPI_I2S_GetFlagStatus(SPI2,SPI_I2S_FLAG_RXNE) == RESET)
	{
		RxWait++;
		if(RxWait>250)        //等待时间过长则放弃本次读写
		return 0;
	}
	
	return SPI_I2S_ReceiveData(SPI2);//将读到的字节返回
}

