#ifndef __SYSTEM_H
#define __SYSTEM_H

#include "stm32f4xx.h"                  // Device header
#include "LED.h"
#include "Delay.h"
#include "system_clock.h"
#include "USART3.h"
#include "JY901.h"
#include <stdio.h>
#include "Motor.h"
#include "SPI.h"
#include "drv_RF24L01.h"



enum
{
	TX_MODE_1 = 0,		//发送模式1，发送固定的字符串
	TX_MODE_2			//发送模式2，发送串口接收到的数据
};




