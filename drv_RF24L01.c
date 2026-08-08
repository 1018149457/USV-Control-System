#include "stm32f4xx.h"
#include "drv_RF24L01.h"
#include "Delay.h"
#include "USART3.h"             
#include "SPI.h"
#include <stdio.h>

// 全局模式标志（初始化为接收模式，确保上电后能接收）
NRF24L01_ModeTypeDef g_NrfMode = MODE_RX;	

uint8_t updown_data = 0;
uint8_t leftright_data = 0;


const uint8_t TX_ADDRESS[TX_ADR_WIDTH]={0xFF, 0xFF, 0xFF, 0xFF, 0xFF}; 
const uint8_t RX_ADDRESS[RX_ADR_WIDTH]={0xFF, 0xFF, 0xFF, 0xFF, 0x01}; 
void check(void)
{
// 验证地址是否正确写入（放在Init函数最后）
uint8_t txAddrRead[TX_ADR_WIDTH] = {0};
uint8_t rxAddrP0Read[RX_ADR_WIDTH] = {0};
// 读取TX_ADDR寄存器
NRF24L01_Read_Buf(TX_ADDR, txAddrRead, TX_ADR_WIDTH);
// 读取RX_ADDR_P0寄存器
NRF24L01_Read_Buf(RX_ADDR_P0, rxAddrP0Read, RX_ADR_WIDTH);

// 对比读取值与配置值（调试时用串口打印）

for(int i=0; i<TX_ADR_WIDTH; i++) printf("%02X ", RX_ADDRESS[i]);
printf("\nTX_ADDR读取值：");
for(int i=0; i<TX_ADR_WIDTH; i++) printf("%02X ", txAddrRead[i]);

printf("\nRX_ADDR_P0配置值：");
for(int i=0; i<RX_ADR_WIDTH; i++) printf("%02X ", TX_ADDRESS[i]);
printf("\nRX_ADDR_P0读取值：");
for(int i=0; i<RX_ADR_WIDTH; i++) printf("%02X ", rxAddrP0Read[i]);

}
				//轮船地址

// 新增：中断接收相关全局变量（volatile确保内存可见性）
volatile uint8_t nrfRxState = 0;            // 0:等待帧头,1:等待子帧头,2:接收updown,3:接收leftright,4:等待帧尾
volatile uint8_t nrfRxIndex = 0;            // 接收索引
volatile uint8_t nrfRxBuffer[PACKET_LENGTH];// 临时缓冲区
JoystickData nrfCurrentJoystickData = {0, 0};// 当前摇杆数据
ReceivedPacket nrfPacketBuffer[BUFFER_SIZE];// 数据包缓冲区
uint8_t nrfBufferIndex = 0;                 // 缓冲区索引
uint8_t nrfPacketCount = 0;                 // 有效包数量
volatile uint8_t nrfIrqTriggered = 0;       // 中断触发标志

// 原有宏定义和引脚操作函数保持不变...
#define START_BYTE1 0x24
#define START_BYTE2 0x01
#define END_BYTE    0x26




void W_SS(uint8_t BitValue)
{
	GPIO_WriteBit(CSN_Port, CSN_Pin, (BitAction)BitValue);
} 

void W_CE(uint8_t BitValue)
{
	GPIO_WriteBit(CE_Port, CE_Pin, (BitAction)BitValue);
} 

void W_SCK(uint8_t BitValue)
{
	GPIO_WriteBit(SCK_Port, SCK_Pin, (BitAction)BitValue);
} 

void W_MOSI(uint8_t BitValue)
{
	GPIO_WriteBit(MOSI_Port, MOSI_Pin,(BitAction)BitValue);
} 

uint8_t R_MISO(void)
{
	return GPIO_ReadInputDataBit(MISO_Port, MISO_Pin);
}

uint8_t R_IRQ(void)
{
	return GPIO_ReadInputDataBit(IRQ_Port, IRQ_Pin);
}


void NRF24L01_GpioInit( void )              
{
	RCC_AHB1PeriphClockCmd( RCC_AHB1Periph_GPIOA |RCC_AHB1Periph_GPIOB,ENABLE );	//开启GPIOA,B时钟	
    GPIO_InitTypeDef	RF24L01_GpioInitStructer;
//配置推挽输出	
	RF24L01_GpioInitStructer.GPIO_Mode = GPIO_Mode_OUT;                
	RF24L01_GpioInitStructer.GPIO_OType = GPIO_OType_PP;
    RF24L01_GpioInitStructer.GPIO_PuPd = GPIO_PuPd_NOPULL;            //无上拉下拉
	RF24L01_GpioInitStructer.GPIO_Speed = GPIO_Speed_50MHz;
	RF24L01_GpioInitStructer.GPIO_Pin = CE_Pin | CSN_Pin;             //CE   CSN
	
	GPIO_Init(GPIOB, &RF24L01_GpioInitStructer);	  		
	
	  //CE

//配置上拉输入
	RF24L01_GpioInitStructer.GPIO_Mode = GPIO_Mode_IN;                
    RF24L01_GpioInitStructer.GPIO_PuPd =  GPIO_PuPd_DOWN;    		
	RF24L01_GpioInitStructer.GPIO_Speed = GPIO_Speed_50MHz;
	RF24L01_GpioInitStructer.GPIO_Pin =  IRQ_Pin; 
	GPIO_Init( GPIOB, &RF24L01_GpioInitStructer );    //IRQ
	
	// 配置IRQ引脚为输入，用于外部中断
    RF24L01_GpioInitStructer.GPIO_Pin = IRQ_Pin;
    RF24L01_GpioInitStructer.GPIO_Mode = GPIO_Mode_IN;
    RF24L01_GpioInitStructer.GPIO_PuPd = GPIO_PuPd_UP; // 上拉输入，IRQ低电平有效
    GPIO_Init(GPIOB, &RF24L01_GpioInitStructer);
	
	
   GPIO_SetBits(GPIOB,CE_Pin | CSN_Pin);
	
	SPI2_Init();
	GPIO_ResetBits(GPIOB,CE_Pin);           //使能24L01
	GPIO_SetBits(GPIOB,CSN_Pin);						//SPI片选取消
	
	// 初始化外部中断
    NRF24_EXTI_Init();
	
}

uint8_t SPI_SwapByte(uint8_t Byte)  
{
	uint8_t i;
	for(i = 0; i < 8; i ++) 
	{
		if((uint8_t)(Byte & 0x80) == 0x80)
		{
			W_MOSI(1);
		} 		
		else 
		{
			W_MOSI(0);
		}			
		Byte = (Byte << 1);			
		W_SCK(1);					
		Byte |= R_MISO();	        
		W_SCK(0);					
	}
	return Byte;
}

//***********************************************************
uint8_t NRF24L01_Write_Reg(uint8_t reg, uint8_t value)
{

	uint8_t status;	
	GPIO_ResetBits(GPIOB,CSN_Pin);                  //使能SPI传输
//	W_SS(0);
	status =SPI2_ReadWriteByte(reg);//发送寄存器号 
//	status = SPI_SwapByte(reg);
//	SPI_SwapByte(value);
	SPI2_ReadWriteByte(value);      //写入寄存器的值
	GPIO_SetBits(GPIOB,CSN_Pin);                 //禁止SPI传输	   
	return(status);       			//返回状态值
}
//***********************************************************

//***********************************************************
//读取SPI寄存器值
//reg：要读的寄存器值
uint8_t NRF24L01_Read_Reg(uint8_t Reg)
{

	u8 reg_val;	    
 	GPIO_ResetBits(GPIOB,CSN_Pin);          //使能SPI传输		
	SPI2_ReadWriteByte(Reg);   //发送寄存器号
	reg_val=SPI2_ReadWriteByte(0XFF);//读取寄存器内容
	GPIO_SetBits(GPIOB,CSN_Pin);          //禁止SPI传输		    
	return(reg_val);           //返回状态值
//	
//	uint8_t Value;

//	W_SS(0);              
//  SPI_SwapByte(Reg);		
//	Value = SPI_SwapByte(NOP);
//	W_SS(1);             	

//	return Value;
}

//***********************************************************

//在指定位置读出指定长度的数据
uint8_t NRF24L01_Read_Buf(uint8_t Reg, uint8_t *Buf, uint8_t Len)
{
      
		u8 status,u8_ctr;	       
  	GPIO_ResetBits(GPIOB,CSN_Pin);           //使能SPI传输
  	status=SPI2_ReadWriteByte(Reg);//发送寄存器值(位置),并读取状态值   	   
		for(u8_ctr=0;u8_ctr<Len;u8_ctr++)Buf[u8_ctr]=SPI2_ReadWriteByte(0XFF);//读出数据
  	GPIO_SetBits(GPIOB,CSN_Pin);       //关闭SPI传输
  	return status;        //返回读到的状态值
}


//在指定位置写指定长度的数据
//reg:寄存器(位置)
//*pBuf:数据指针
//len:数据长度
//返回值,此次读到的状态寄存器值
uint8_t NRF24L01_Write_Buf(uint8_t Reg, uint8_t *Buf, uint8_t Len)
{
        
	u8 status,u8_ctr;	    
 	GPIO_ResetBits(GPIOB,CSN_Pin);          //使能SPI传输
	status = SPI2_ReadWriteByte(Reg);//发送寄存器值(位置),并读取状态值
	for(u8_ctr=0; u8_ctr<Len; u8_ctr++)
	{
		SPI2_ReadWriteByte(*Buf++); //写入数据	
  }		
	GPIO_SetBits(GPIOB,CSN_Pin);       //关闭SPI传输
	return status;          //返回读到的状态值
}							  					   


//启动NRF24L01读取一次数据
//txbuf:待发送数据首地址
//返回值:0，接收完成；其他，错误代码
u8 NRF24L01_RxPacket(u8 *rxbuf)
{
	u8 sta;		    							   
	SPI2_SetSpeed(SPI_BaudRatePrescaler_8); //spi速度为9Mhz（24L01的最大SPI时钟为10Mhz）   
	sta=NRF24L01_Read_Reg(STATUS);  //读取状态寄存器的值    	 
	NRF24L01_Write_Reg(nRF_WRITE_REG+STATUS,sta); //清除TX_DS或MAX_RT中断标志
	if(sta&RX_OK)//接收到数据
	{
		W_CE(0);
		NRF24L01_Read_Buf(RD_RX_PLOAD,rxbuf,RX_PLOAD_WIDTH);//读取数据
		NRF24L01_Write_Reg(FLUSH_RX,0xff);//清除RX FIFO寄存器 
		W_CE(0);
		return 0; 
	}	   
	return 1;//没收到任何数据
}	


//启动NRF24L01发送一次数据
//txbuf:待发送数据首地址
//返回值:发送完成状况
u8 NRF24L01_TxPacket(u8 *txbuf)
{
	u8 sta;
 	SPI2_SetSpeed(SPI_BaudRatePrescaler_8);//spi速度为9Mhz（24L01的最大SPI时钟为10Mhz）   
	GPIO_ResetBits(GPIOB,CE_Pin);  //0
	
	sta=NRF24L01_Read_Reg(STATUS);  //读取状态寄存器的值
	
  NRF24L01_Write_Buf(WR_TX_PLOAD,txbuf,TX_PLOAD_WIDTH);//写数据到TX BUF  32个字节

 	GPIO_SetBits(GPIOB,CE_Pin);//启动发送	   
	
//	while(NRF24L01_IRQ!=0);//等待发送完成
//	while(GPIO_ReadInputDataBit(IRQ_Port,IRQ_Pin) != 0)
	while(R_IRQ() == 1);
	
	   

	if(sta&MAX_TX)//达到最大重发次数
	{
		NRF24L01_Write_Reg(FLUSH_TX,0xFF);//清除TX FIFO寄存器 
		NRF24L01_Write_Reg(nRF_WRITE_REG+STATUS,sta); //清除TX_DS或MAX_RT中断标志
		return MAX_TX; 
	}
	if(sta&TX_OK)//发送完成
	{
		NRF24L01_Write_Reg(nRF_WRITE_REG+STATUS,sta); //清除TX_DS或MAX_RT中断标志
		return TX_OK;
	}
	NRF24L01_Write_Reg(nRF_WRITE_REG+STATUS,sta); //清除TX_DS或MAX_RT中断标志
	return 0xFF;//其他原因发送失败
}


/**
  * @brief :清空TX缓冲区
  * @param :无
  * @note  :无
  * @retval:无
  */
void NRF24L01_Flush_Tx_Fifo ( void )
{
    GPIO_ResetBits(GPIOB,CSN_Pin);          //使能SPI传输
	
    SPI2_ReadWriteByte( FLUSH_TX ); 	//清TX FIFO命令
	
   GPIO_SetBits(GPIOB,CSN_Pin);       //关闭SPI传输
}
/**
  * @brief :清空RX缓冲区
  * @param :无
  * @note  :无
  * @retval:无
  */
void NRF24L01_Flush_Rx_Fifo( void )
{
     GPIO_ResetBits(GPIOB,CSN_Pin);          //使能SPI传输
	
    SPI2_ReadWriteByte( FLUSH_RX ); 	//清RX FIFO命令
	
   GPIO_SetBits(GPIOB,CSN_Pin);       //关闭SPI传输
}



// 通用初始化函数：完成NRF24L01的基础配置
// 包括RF参数、通道设置、自动应答等公共配置
void NRF24L01_Init(void)
{
    GPIO_ResetBits(GPIOB, CE_Pin);  // 先拉低CE，确保模块处于待机状态
    NRF24L01_GpioInit();
    // 基础配置
    NRF24L01_Write_Reg(nRF_WRITE_REG + CONFIG, 0x00);  // 先清除配置
       // 清除状态寄存器标志位
    NRF24L01_Write_Reg(nRF_WRITE_REG + STATUS, 0x70);
    
	// 公共射频参数配置
    NRF24L01_Write_Reg(nRF_WRITE_REG + RF_CH, 40);      // 设置RF通道为40
    NRF24L01_Write_Reg(nRF_WRITE_REG + RF_SETUP, 0x0f); // 0db增益,2Mbps,低噪声增益开启
    
    // 公共应答配置
    NRF24L01_Write_Reg(nRF_WRITE_REG + EN_AA, 0x01);    // 使能通道0的自动应答
    NRF24L01_Write_Reg(nRF_WRITE_REG + EN_RXADDR, 0x01); // 使能通道0的接收地址
      // 配置RX特有参数
    NRF24L01_Write_Reg(nRF_WRITE_REG + RX_PW_P0, RX_PLOAD_WIDTH); // 接收数据宽度
	 // 配置TX特有参数
    NRF24L01_Write_Reg(nRF_WRITE_REG + SETUP_RETR, 0x1a); // 自动重发设置:500us+86us, 10次
	NRF24L01_Write_Buf(nRF_WRITE_REG + TX_ADDR, (u8*)RX_ADDRESS, TX_ADR_WIDTH); // 写入TX地址和ACK地址
	NRF24L01_Write_Buf(nRF_WRITE_REG + RX_ADDR_P0, (u8*)TX_ADDRESS, RX_ADR_WIDTH);
    // 清空FIFO
    NRF24L01_Flush_Rx_Fifo();
    NRF24L01_Flush_Tx_Fifo();
    GPIO_SetBits(GPIOB, CE_Pin);    // 拉高CE，进入接收模式 
 
}

// 设置为RX模式
void NRF24L01_SetRXMode(void)
{
    GPIO_ResetBits(GPIOB, CE_Pin);  // 拉低CE，准备配置
	NRF24L01_Write_Reg(nRF_WRITE_REG + CONFIG, 0x0f); // 配置为接收模式: PWR_UP=1, EN_CRC=1, 16BIT_CRC=1, PRIM_RX=1
    GPIO_SetBits(GPIOB, CE_Pin);    // 拉高CE，进入接收模式
}

// 设置为TX模式
void NRF24L01_SetTXMode(void)
{
    GPIO_ResetBits(GPIOB, CE_Pin);  // 拉低CE，准备配置
	
   // NRF24L01_Write_Buf(nRF_WRITE_REG + RX_ADDR_P0, (u8*)TX_ADDRESS, RX_ADR_WIDTH); // ACK地址
   NRF24L01_Write_Reg(nRF_WRITE_REG + CONFIG, 0x0e);// 配置为发送模式: PWR_UP=1, EN_CRC=1, 16BIT_CRC=1, PRIM_RX=0
   GPIO_SetBits(GPIOB, CE_Pin);    // 拉高CE，进入发送模式
    Delay_ms(1);                    // 等待稳定
}


uint8_t NRF24L01_Check(void)
{

	u8 buf[5]={0XA5,0XA5,0XA5,0XA5,0XA5};
	u8 i;
	SPI2_SetSpeed(SPI_BaudRatePrescaler_4); //spi速度为9Mhz（24L01的最大SPI时钟为10Mhz）   	 
	NRF24L01_Write_Buf(nRF_WRITE_REG+TX_ADDR,buf,5);//写入5个字节的地址.	
	NRF24L01_Read_Buf(TX_ADDR,buf,5); //读出写入的地址  
	for(i=0;i<5;i++)if(buf[i]!=0XA5)break;	 							   
	if(i!=5)return 1;//检测24L01错误	
	return 0;		 //检测到24L01
}			
//***********************************************************
// 新增：配置NRF24L01的IRQ引脚为外部中断
void NRF24_EXTI_Init(void) {
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_SYSCFG, ENABLE);  // 使能SYSCFG时钟
    
    // 配置中断线与GPIO映射
    SYSCFG_EXTILineConfig(EXTI_PortSourceGPIOB, EXTI_PinSource11);  // IRQ_Pin=PB11
    
    EXTI_InitTypeDef EXTI_InitStruct;
    EXTI_InitStruct.EXTI_Line = EXTI_Line11;                  // 对应PB11
    EXTI_InitStruct.EXTI_Mode = EXTI_Mode_Interrupt;          // 中断模式
    EXTI_InitStruct.EXTI_Trigger = EXTI_Trigger_Falling;      // 下降沿触发（IRQ低电平有效）
    EXTI_InitStruct.EXTI_LineCmd = ENABLE;
    EXTI_Init(&EXTI_InitStruct);
    
    // 配置NVIC
    NVIC_InitTypeDef NVIC_InitStruct;
    NVIC_InitStruct.NVIC_IRQChannel = EXTI15_10_IRQn;         // PB11属于EXTI15_10中断线
    NVIC_InitStruct.NVIC_IRQChannelPreemptionPriority = 1;     // 抢占优先级（低于系统核心中断）
    NVIC_InitStruct.NVIC_IRQChannelSubPriority = 1;            // 子优先级
    NVIC_InitStruct.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStruct);
}


void EXTI15_10_IRQHandler(void) {
    if (EXTI_GetITStatus(EXTI_Line11) != RESET) {
        uint8_t rxData[RX_PLOAD_WIDTH];  // 临时存储NRF接收的数据
        uint8_t status;
        
        // 读取NRF24L01状态，判断是否接收完成
        status = NRF24L01_Read_Reg(STATUS);
        if (status & RX_OK) {  // 接收完成标志
            // 读取接收数据
            NRF24L01_Read_Buf(RD_RX_PLOAD, rxData, RX_PLOAD_WIDTH);
            // 清除中断标志和FIFO
            NRF24L01_Write_Reg(nRF_WRITE_REG + STATUS, status);
            NRF24L01_Write_Reg(FLUSH_RX, 0xFF);
            
            // 用状态机解析数据帧（同E32逻辑）
            for (uint8_t i = 0; i < RX_PLOAD_WIDTH; i++) {
                uint8_t byte = rxData[i];
                switch (nrfRxState) {
                    case 0:  // 等待帧头0x24
                        if (byte == FRAME_HEADER) {
                            nrfRxBuffer[nrfRxIndex++] = byte;
                            nrfRxState = 1;
                        }
                        break;
                    case 1:  // 等待子帧头0x01
                        nrfRxBuffer[nrfRxIndex++] = byte;
                        if (byte == FRAME_SUBHEAD) {
                            nrfRxState = 2;
                        } else {
                            // 子帧头错误，重置
                            nrfRxState = 0;
                            nrfRxIndex = 0;
                        }
                        break;
                    case 2:  // 接收updown数据
                        nrfRxBuffer[nrfRxIndex++] = byte;
                        nrfCurrentJoystickData.updown = byte;
                        nrfRxState = 3;
                        break;
                    case 3:  // 接收leftright数据
                        nrfRxBuffer[nrfRxIndex++] = byte;
                        nrfCurrentJoystickData.leftright = byte;
                        nrfRxState = 4;
                        break;
                    case 4:  // 等待帧尾0x26
                        nrfRxBuffer[nrfRxIndex++] = byte;
                        if (byte == FRAME_TAIL && nrfRxIndex == PACKET_LENGTH) {
                            // 数据帧有效，存入缓冲区
                            memcpy(&nrfPacketBuffer[nrfBufferIndex], nrfRxBuffer, PACKET_LENGTH);
                            nrfPacketBuffer[nrfBufferIndex].valid = 1;
                            // 更新缓冲区索引
                            nrfBufferIndex = (nrfBufferIndex + 1) % BUFFER_SIZE;
                            if (nrfPacketCount < BUFFER_SIZE) {
                                nrfPacketCount++;
                            }
                        }
                        // 重置状态机，准备下一帧
                        nrfRxState = 0;
                        nrfRxIndex = 0;
                        break;
                    default:
                        nrfRxState = 0;
                        nrfRxIndex = 0;
                        break;
                }
            }
            nrfIrqTriggered = 1;  // 标记中断触发
        }
        EXTI_ClearITPendingBit(EXTI_Line11);  // 清除中断标志
    }
}

// 新增：获取当前摇杆数据（关闭中断防止冲突）
JoystickData NRF24_GetJoystickData(void) {
    JoystickData temp;
    EXTI_ClearITPendingBit(EXTI_Line11);
    NVIC_DisableIRQ(EXTI15_10_IRQn);  // 关闭中断
    temp = nrfCurrentJoystickData;
    NVIC_EnableIRQ(EXTI15_10_IRQn);   // 开启中断
    return temp;
}
