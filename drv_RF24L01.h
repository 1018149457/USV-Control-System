#ifndef __DRV_RF24L01_H__
#define __DRV_RF24L01_H__

#include "stm32f4xx.h"                  // Device header

//24L01发送接收数据宽度定义
#define TX_ADR_WIDTH    5     //5字节地址宽度
#define RX_ADR_WIDTH    5     //5字节地址宽度
#define TX_PLOAD_WIDTH  32    //32字节有效数据宽度
#define RX_PLOAD_WIDTH  32    //32字节有效数据宽度

typedef enum _RunMode
{
	DiffRunMode=0,							//直接控制模式
	AutoRunMode,									//自动运行模式
	AutoReturnMode,							//自动返航模式
	
}eRunMode;


// 数据帧定义
#define FRAME_HEADER 0x24    // 帧头（同E32）
#define FRAME_SUBHEAD 0x01   // 子帧头（同E32）
#define FRAME_TAIL 0x26      // 帧尾（同E32）
#define PACKET_LENGTH 5      // 完整帧长度（头+子头+2数据+尾）
#define BUFFER_SIZE 50       // 接收缓冲区大小


// [帧头(1字节)] [子帧头(1字节)] [数据体(n字节)] [帧尾(1字节)]
/*#define FRAME_HEADER  0x24    // 主帧头（固定）
#define FRAME_TAIL    0x26    // 帧尾（固定）
#define FRAME_SUBHEAD1 0x01   // 子帧头1：对应遥控模式
#define FRAME_SUBHEAD2 0x02   // 子帧头2：对应自动导航模式
#define FRAME_SUBHEAD3 0x03   // 子帧头3：对应自动返航模式*/

typedef struct {
    uint8_t updown;     // 上下方向值(0-100)
    uint8_t leftright;  // 左右方向值(0-100)
} JoystickData;
typedef struct {
    uint8_t data[PACKET_LENGTH];  // 原始数据
    uint8_t valid;                // 有效标志(1:有效)
} ReceivedPacket;

// 定义模式枚举
typedef enum {
    MODE_RX = 0,  // 接收模式
    MODE_TX       // 发送模式
} NRF24L01_ModeTypeDef;




/**********  NRF24L01引脚定义  ***********/
#define IRQ_Port	GPIOB               
#define CE_Port		GPIOB									
#define CSN_Port	GPIOB                  
#define SCK_Port	GPIOB									
#define MOSI_Port	GPIOB									
#define MISO_Port	GPIOB

#define IRQ_Pin		GPIO_Pin_11					
#define CE_Pin		GPIO_Pin_10				
#define CSN_Pin		GPIO_Pin_12           
#define SCK_Pin		GPIO_Pin_13					
#define MOSI_Pin	GPIO_Pin_15				
#define MISO_Pin	GPIO_Pin_14						

/**********  NRF24L01寄存器操作命令  ***********/
#define nRF_READ_REG        0x00 
#define nRF_WRITE_REG       0x20 
#define RD_RX_PLOAD     0x61  
#define WR_TX_PLOAD     0xA0  
#define FLUSH_TX        0xE1  
#define FLUSH_RX        0xE2  
#define REUSE_TX_PL     0xE3  
#define NOP             0xFF  
/**********  NRF24L01寄存器地址   *************/
#define CONFIG          0x00                           
#define EN_AA           0x01  
#define EN_RXADDR       0x02  
#define SETUP_AW        0x03  
#define SETUP_RETR      0x04  
#define RF_CH           0x05  
#define RF_SETUP        0x06  
#define STATUS          0x07  
#define OBSERVE_TX      0x08  
#define CD              0x09  
#define RX_ADDR_P0      0x0A  
#define RX_ADDR_P1      0x0B  
#define RX_ADDR_P2      0x0C  
#define RX_ADDR_P3      0x0D  
#define RX_ADDR_P4      0x0E  
#define RX_ADDR_P5      0x0F  
#define TX_ADDR         0x10  
#define RX_PW_P0        0x11   
#define RX_PW_P1        0x12   
#define RX_PW_P2        0x13   
#define RX_PW_P3        0x14   
#define RX_PW_P4        0x15  
#define RX_PW_P5        0x16  
#define FIFO_STATUS     0x17  

/******   STATUS寄存器bit位定义      *******/
#define MAX_TX  	0x10  	  //达到最大发送次数中断
#define TX_OK   	0x20  	  //TX发送完成中断
#define RX_OK   	0x40  	  //接收到数据中断

/********* 24l01操作线 **********/

#define BITBAND(addr, bitnum) ((addr & 0xF0000000)+0x2000000+((addr &0xFFFFF)<<5)+(bitnum<<2)) 
#define MEM_ADDR(addr)  *((volatile unsigned long  *)(addr))
#define BIT_ADDR(addr, bitnum)   MEM_ADDR(BITBAND(addr, bitnum))

//GPIO ODR和IDR寄存器地址映射
#define GPIOA_ODR_Addr    (GPIOA_BASE+12) //0x4001080C
#define GPIOB_ODR_Addr    (GPIOB_BASE+12) //0x40010C0C
#define GPIOC_ODR_Addr    (GPIOC_BASE+12) //0x4001100C

#define GPIOA_IDR_Addr    (GPIOA_BASE+8)  //0x40010808
#define GPIOB_IDR_Addr    (GPIOB_BASE+8)  //0x40010C08
#define GPIOC_IDR_Addr    (GPIOC_BASE+8)  //0x40011008



// 单独操作GPIO的某一个IO口，n(0～16),n表示具体是哪一个IO口
#define PAout(n)   BIT_ADDR(GPIOA_ODR_Addr,n)  //输出
#define PAin(n)    BIT_ADDR(GPIOA_IDR_Addr,n)  //输入

#define PBout(n)   BIT_ADDR(GPIOB_ODR_Addr,n)  //输出
#define PBin(n)    BIT_ADDR(GPIOB_IDR_Addr,n)  //输入

#define PCout(n)   BIT_ADDR(GPIOC_ODR_Addr,n)  //输出
#define PCin(n)    BIT_ADDR(GPIOC_IDR_Addr,n)  //输入

#define NRF24L01_CE  PBout(12) //24l01片选信号
#define NRF24L01_CSN PBout(10) //SPI片选信号
#define NRF24L01_IRQ PBin(11) //IRQ主机数据输入

void W_SS(uint8_t BitValue);

void W_CE(uint8_t BitValue);
void W_SCK(uint8_t BitValue);
void W_MOSI(uint8_t BitValue);
uint8_t R_MISO(void);
uint8_t R_IRQ(void);
void NRF24L01_Pin_Init(void);
uint8_t SPI_SwapByte(uint8_t Byte);
uint8_t NRF24L01_Write_Reg(uint8_t reg, uint8_t value);
uint8_t NRF24L01_Read_Reg(uint8_t Reg);
uint8_t NRF24L01_Read_Buf(uint8_t Reg, uint8_t *Buf, uint8_t Len);
uint8_t NRF24L01_Write_Buf(uint8_t Reg, uint8_t *Buf, uint8_t Len);
u8 NRF24L01_RxPacket(u8 *rxbuf);
u8 NRF24L01_TxPacket(u8 *txbuf);	   
void NRF24L01_RX_Mode(void);
void NRF24L01_TX_Mode(void);
uint8_t NRF24L01_Check(void);
void NRF24_EXTI_Init(void);
void ProcessReceivedData(uint8_t *data);
void EXTI15_10_IRQHandler(void);
// 声明中断触发标志变量（供外部访问）
extern volatile uint8_t nrfIrqTriggered;

// 声明获取摇杆数据的函数
JoystickData NRF24_GetJoystickData(void);

#endif

