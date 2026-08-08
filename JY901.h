#ifndef __JY901_H
#define __JY901_H

#include "stm32f4xx.h"





// ********************************************************
// *  Global Variables-----------------------------------*/
#define SAVE 			0x00
#define CALSW 		0x01
#define RSW 			0x02
#define RRATE			0x03
#define BAUD 			0x04
#define AXOFFSET	0x05
#define AYOFFSET	0x06
#define AZOFFSET	0x07
#define GXOFFSET	0x08
#define GYOFFSET	0x09
#define GZOFFSET	0x0a
#define HXOFFSET	0x0b
#define HYOFFSET	0x0c
#define HZOFFSET	0x0d
#define D0MODE		0x0e
#define D1MODE		0x0f
#define D2MODE		0x10
#define D3MODE		0x11
#define D0PWMH		0x12
#define D1PWMH		0x13
#define D2PWMH		0x14
#define D3PWMH		0x15
#define D0PWMT		0x16
#define D1PWMT		0x17
#define D2PWMT		0x18
#define D3PWMT		0x19
#define IICADDR		0x1a
#define LEDOFF 		0x1b
#define GPSBAUD		0x1c

#define YYMM				0x30
#define DDHH				0x31
#define MMSS				0x32
#define MS					0x33
#define AX					0x34
#define AY					0x35
#define AZ					0x36
#define GX					0x37
#define GY					0x38
#define GZ					0x39
#define HX					0x3a
#define HY					0x3b
#define HZ					0x3c			
#define Roll				0x3d
#define Pitch				0x3e
#define Yaw					0x3f
#define TEMP				0x40
#define D0Status		0x41
#define D1Status		0x42
#define D2Status		0x43
#define D3Status		0x44
#define PressureL		0x45
#define PressureH		0x46
#define HeightL			0x47
#define HeightH			0x48
#define LonL				0x49
#define LonH				0x4a
#define LatL				0x4b
#define LatH				0x4c
#define GPSHeight   0x4d
#define GPSYAW      0x4e
#define GPSVL				0x4f
#define GPSVH				0x50
#define q0          0x51
#define q1          0x52
#define q2          0x53
#define q3          0x54
      
#define DIO_MODE_AIN 0
#define DIO_MODE_DIN 1
#define DIO_MODE_DOH 2
#define DIO_MODE_DOL 3
#define DIO_MODE_DOPWM 4
#define DIO_MODE_GPS 5		


// 定义结构体来存储传感器数据
struct STime			//输出时间
{
    unsigned char ucYear;
    unsigned char ucMonth;
    unsigned char ucDay;
    unsigned char ucHour;
    unsigned char ucMinute;
    unsigned char ucSecond;
    unsigned short usMiliSecond;
};

struct SAcc			//输出加速度
{
    short a[3];		//加速度X、加速度Y
    short T;			//温度低8位,温度高8位,温度=((TH<<8)|TL) /100 ℃
};

struct SGyro		//输出角速度
{
    short w[3];
    short T;
};

struct SAngle		//输出角度
{
    short Angle[3];
    short T;
};

struct SMag			//输出磁场
{
    short h[3];
    short T;
};

struct SDStatus		//输出端口状态
{
    short sDStatus[4];
};

struct SPress		//输出气压、高度
{
    long lPressure;
    long lAltitude;
};

struct SLonLat		//输出经纬度
{
    long lLon;			//经度
    long lLat;			//纬度
};

struct SGPSV		//输出地速
{
    short sGPSHeight;					//GPS海拔
    short sGPSYaw;						//GPS航向
    long lGPSVelocity;				//GPS地速
};

struct SQ				//输出四元素
{
    short q[4];
};


extern float Gro_Year, Gro_Month, Gro_Day, Gro_Hour, Gro_Minute, Gro_Second, Gro_MiliSecond;
extern float Gro_ax, Gro_ay, Gro_az, Gro_Tempreture;
extern float Gro_wx, Gro_wy, Gro_wz;
extern float Gro_Anglex, Gro_Angley, Gro_Anglez;
extern float Gro_Pressure, Gro_Altitude;
extern float Gro_Lon, Gro_Lat, Gro_Height, Gro_Yaw, Gro_V;


 void JY901S_Init(void);
void UART5_SendChar(uint16_t Data);
void UART5SendCmd(char cmd[]);
void UART5_IRQHandler(void);
#endif

