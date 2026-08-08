#include "stm32f4xx.h"                  // Device header
#include "JY901.h"
#include "system_clock.h"

// 定义接收缓冲区和相关变量
#define UART5_RX_Buffer_Length 11
uint8_t UART5_RX_Buffer[UART5_RX_Buffer_Length];
uint8_t UART5_RX_Cnt = 0;
uint8_t JY901SReceiveState = 0;
uint8_t JY901SReceiveBuffer[UART5_RX_Buffer_Length];
uint8_t JY901SReceiveDataCnt = 0;

struct STime stcTime;
struct SAcc stcAcc;
struct SGyro stcGyro;
struct SAngle stcAngle;
struct SMag stcMag;
struct SDStatus stcDStatus;
struct SPress stcPress;
struct SLonLat stcLonLat;
struct SGPSV stcGPSV;
struct SQ stcQ;

float Gro_Year, Gro_Month, Gro_Day, Gro_Hour, Gro_Minute, Gro_Second, Gro_MiliSecond;
float Gro_ax, Gro_ay, Gro_az, Gro_Tempreture;
float Gro_wx, Gro_wy, Gro_wz;
float Gro_Anglex, Gro_Angley, Gro_Anglez;
float Gro_Pressure, Gro_Altitude;
float Gro_Lon, Gro_Lat, Gro_Height, Gro_Yaw, Gro_V;

//给陀螺仪发送命令
const char ACCCALSW[5] = {0XFF,0XAA,0X01,0X01,0X00};//进入加速度校准模式
const char SAVACALSW[5]= {0XFF,0XAA,0X00,0X00,0X00};//保存当前配置

/*
示例：FF AA 03 03 00（设置1Hz输出）		
不回传：FF AA 03 0D 00（不回传）	
注：HWT906，WT931可以输出500Hz，1000Hz.
FF AA 03 0C 00 : 500Hz
FF AA 03 0D 00 : 1000Hz
FF AA 03 10 00  :  单次回传
WT9011G4K可以输出500Hz，1000Hz，2000Hz原始六轴数据.
FF AA 03 0C 00 : 单次回传
FF AA 03 0D 00 : 500Hz
FF AA 03 0E 00  : 1000Hz
FF AA 03 0F 00  : 2000Hz			
*/

void JY901S_Init(void) 
{
	SystemClock_Config();
    GPIO_InitTypeDef GPIO_InitStructure;
    USART_InitTypeDef USART_InitStructure;
    NVIC_InitTypeDef NVIC_InitStructure;
// 使能GPIO和UART时钟
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOC | RCC_AHB1Periph_GPIOD, ENABLE);
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_UART5, ENABLE);
// 配置PC12和PD2为复用功能
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_12;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
    GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_NOPULL;
    GPIO_Init(GPIOC, &GPIO_InitStructure);
	
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_2;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
    GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_UP;
    GPIO_Init(GPIOD, &GPIO_InitStructure);

    // 将PC12和PD2连接到UART5
    GPIO_PinAFConfig(GPIOC, GPIO_PinSource12, GPIO_AF_UART5);
    GPIO_PinAFConfig(GPIOD, GPIO_PinSource2, GPIO_AF_UART5);

    // UART5配置
    USART_InitStructure.USART_BaudRate = 115200;
    USART_InitStructure.USART_WordLength = USART_WordLength_8b;
    USART_InitStructure.USART_StopBits = USART_StopBits_1;
    USART_InitStructure.USART_Parity = USART_Parity_No;
    USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    USART_InitStructure.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;
    USART_Init(UART5, &USART_InitStructure);

    // 配置NVIC
    NVIC_InitStructure.NVIC_IRQChannel = UART5_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 0;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 1;
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStructure);

	USART_ITConfig(UART5, USART_IT_RXNE, ENABLE);// 使能UART5接收中断  
    USART_Cmd(UART5, ENABLE);// 使能UART5
}

void UART5_SendChar(uint16_t Data)
{

	while(USART_GetFlagStatus(UART5, USART_FLAG_TC) == RESET);	//保证上一次的数据传输已经结束	
	USART_SendData(UART5, Data);
		
}
//用串口5给JY模块发送指令
void UART5SendCmd(char cmd[])
{
	char i;
	for(i=0;i<5;i++)
		UART5_SendChar(cmd[i]);
}


// UART5 中断服务子程序
void UART5_IRQHandler(void) 
{
    static uint8_t CheckSum = 0;
    int i = 0;
    uint8_t RxChar;
    if (USART_GetITStatus(UART5, USART_IT_RXNE) != RESET) 
		{
        /* Read one byte from the receive data register */
        RxChar = USART_ReceiveData(UART5);
        USART_ClearITPendingBit(UART5, USART_IT_RXNE);

        // 写入缓存
        UART5_RX_Buffer[UART5_RX_Cnt++] = RxChar;
        if (UART5_RX_Cnt >= UART5_RX_Buffer_Length) UART5_RX_Cnt = 0;

        switch (JY901SReceiveState) 
			{
            case 0:              // 接收同步字符               
            {
                JY901SReceiveBuffer[0] = RxChar;
                if (JY901SReceiveBuffer[0] == 0x55) 
				{
                    CheckSum = JY901SReceiveBuffer[0];
                    JY901SReceiveState++;
                    JY901SReceiveDataCnt = 1;
                }
            } break;
            case 1:              // 接收数据
            {
                JY901SReceiveBuffer[JY901SReceiveDataCnt] = RxChar;
                JY901SReceiveDataCnt++;
                CheckSum += RxChar;
                if (JY901SReceiveDataCnt >= 10)  // 数据不满 11 个，则继续
                    JY901SReceiveState++;
            } break;
            case 2:              // 接收校验和和结束符
            {
                JY901SReceiveBuffer[JY901SReceiveDataCnt] = RxChar;
                if (CheckSum == JY901SReceiveBuffer[10]) // 校验正确
                {
                    switch (JY901SReceiveBuffer[1]) // 判断数据是哪种数据，然后将其拷贝到对应的结构体中并处理
                    {
                        case 0x50:
                            for (i = 0; i < 8; i++) *((uint8_t *)&stcTime + i) = JY901SReceiveBuffer[2 + i];
                            Gro_Year = stcTime.ucYear;
                            Gro_Month = stcTime.ucMonth;
                            Gro_Day = stcTime.ucDay;
                            Gro_Hour = stcTime.ucHour;
                            Gro_Minute = stcTime.ucMinute;
                            Gro_Second = stcTime.ucSecond;
                            Gro_MiliSecond = stcTime.usMiliSecond;
                            break;
                        case 0x51:
                            for (i = 0; i < 8; i++) *((uint8_t *)&stcAcc + i) = JY901SReceiveBuffer[2 + i];
                            Gro_ax = (float)stcAcc.a[0] / 32768 * 16;
                            Gro_ay = (float)stcAcc.a[1] / 32768 * 16;
                            Gro_az = (float)stcAcc.a[2] / 32768 * 16;
                            Gro_Tempreture = (float)stcAcc.T / 100;
                            break;
                        case 0x52:
                            for (i = 0; i < 8; i++) *((uint8_t *)&stcGyro + i) = JY901SReceiveBuffer[2 + i];
                            Gro_wx = (float)stcGyro.w[0] / 32768 * 2000;
                            Gro_wy = (float)stcGyro.w[1] / 32768 * 2000;
                            Gro_wz = (float)stcGyro.w[2] / 32768 * 2000;
                            break;
                        case 0x53:
                            for (i = 0; i < 8; i++) *((uint8_t *)&stcAngle + i) = JY901SReceiveBuffer[2 + i];
                            Gro_Anglex = (float)stcAngle.Angle[0] / 32768 * 180;
                            Gro_Angley = (float)stcAngle.Angle[1] / 32768 * 180;
                            Gro_Anglez = (float)stcAngle.Angle[2] / 32768 * 180;
                            break;
                        case 0x54:
                            for (i = 0; i < 8; i++) *((uint8_t *)&stcMag + i) = JY901SReceiveBuffer[2 + i];
                            break;
                        case 0x55:
                            for (i = 0; i < 8; i++) *((uint8_t *)&stcDStatus + i) = JY901SReceiveBuffer[2 + i];
                            break;
                        case 0x56:
                            for (i = 0; i < 8; i++) *((uint8_t *)&stcPress + i) = JY901SReceiveBuffer[2 + i];
                            Gro_Pressure = stcPress.lPressure;
                            Gro_Altitude = (float)stcPress.lAltitude / 100;
                            break;
                        case 0x57:
                            for (i = 0; i < 8; i++) *((uint8_t *)&stcLonLat + i) = JY901SReceiveBuffer[2 + i];
                            Gro_Lon = (stcLonLat.lLon / 10000000) * 1e6 + (stcLonLat.lLon % 10000000) / 6;
                            Gro_Lat = (stcLonLat.lLat / 10000000) * 1e6 + (stcLonLat.lLat % 10000000) / 6;
                            break;
                        case 0x58:
                            for (i = 0; i < 8; i++) *((uint8_t *)&stcGPSV + i) = JY901SReceiveBuffer[2 + i];
                            Gro_Height = (float)stcGPSV.sGPSHeight / 10;
                            Gro_Yaw = (float)stcGPSV.sGPSYaw / 10;
                            Gro_V = (float)stcGPSV.lGPSVelocity / 1000;
                            break;
                        case 0x59:
                            for (i = 0; i < 8; i++) *((uint8_t *)&stcQ + i) = JY901SReceiveBuffer[2 + i];
                            break;
                        default:
                            break;
                    }
                }
                JY901SReceiveDataCnt = 0;
                JY901SReceiveState = 0;
            } break;
            default:
                break;
        }
    }
    if (USART_GetFlagStatus(UART5, USART_FLAG_ORE) != RESET) 
	{
        USART_ClearFlag(UART5, USART_FLAG_ORE); /* 清除溢出中断 */
        (void)UART5->SR;    /* 先读 SR，再读 DR */
        (void)UART5->DR;
    }
    if (USART_GetFlagStatus(UART5, USART_FLAG_NE) != RESET) 
	{
        USART_ClearFlag(UART5, USART_FLAG_NE);
    }
}
/*
printf("Time: %02d-%02d-%02d %02d:%02d:%02d.%03d\r\n", (int)Gro_Year, (int)Gro_Month, (int)Gro_Day, (int)Gro_Hour, (int)Gro_Minute, (int)Gro_Second, (int)Gro_MiliSecond); // 打印加速度数据
printf("Acceleration: ax = %.2f g, ay = %.2f g, az = %.2f g, Temperature = %.2f °C\r\n", Gro_ax, Gro_ay, Gro_az, Gro_Tempreture);
打印角速度数据
printf("Gyroscope: wx = %.2f °/s, wy = %.2f °/s, wz = %.2f °/s\r\n", Gro_wx, Gro_wy, Gro_wz);
打印角度数据
printf("Angle: AngleX = %.2f °, AngleY = %.2f °, AngleZ = %.2f °\r\n", Gro_Anglex, Gro_Angley, Gro_Anglez);
*********************数据出错********************
打印磁场数据
printf("Magnetic: hx = %d, hy = %d, hz = %d, Temperature = %d\r\n", stcMag.h[0], stcMag.h[1], stcMag.h[2], stcMag.T);
打印端口状态数据
printf("Port Status: sDStatus0 = %d, sDStatus1 = %d, sDStatus2 = %d, sDStatus3 = %d\r\n", stcDStatus.sDStatus[0], stcDStatus.sDStatus[1], stcDStatus.sDStatus[2], stcDStatus.sDStatus[3]);
打印四元数数据
printf("Quaternion: q0 = %d, q1 = %d, q2 = %d, q3 = %d\r\n", stcQ.q[0], stcQ.q[1], stcQ.q[2], stcQ.q[3]);	
*************************************数据出错*******************************************     
*************************************数据为0*******************************************		
 打印气压和高度数据
printf("Pressure: Pressure = %.2f Pa, Altitude = %.2f m\r\n", Gro_Pressure, Gro_Altitude);
打印经纬度数据
printf("LonLat: Lon = %.6f, Lat = %.6f\r\n", Gro_Lon, Gro_Lat);
打印地速数据
printf("GPSV: Height = %.2f m, Yaw = %.2f °, Velocity = %.2f m/s\r\n", Gro_Height, Gro_Yaw, Gro_V);
*************************************数据为0*******************************************  
可以添加适当的延时，避免打印过于频繁 
printf("----------------------------------\r\n");
for (volatile int i = 0; i < 1000000; i++);
*/
