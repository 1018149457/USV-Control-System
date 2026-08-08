#ifndef __MOTOR_H
#define __MOTOR_H



#include "stm32f4xx.h"
// 定义电机控制引脚
#define GL1_PIN         GPIO_Pin_0    //Q1
#define GL2_PIN         GPIO_Pin_1    //Q2
#define GL3_PIN         GPIO_Pin_2   //Q4
#define GL4_PIN         GPIO_Pin_3  //Q3





// 定义电机控制
#define MOTOR_L_GPIO_PORT  GPIOA
#define MOTOR_R_GPIO_PORT  GPIOB

#define PWM_PERIOD   20000   // 20ms周期(50Hz)
#define PWM_MIN      1500    // 1.5ms脉宽(停止)
#define PWM_FORWARD_MAX      2000    // 2ms脉宽(正向全速)
#define PWM_BACKWARD_MAX     1000    // 1ms脉宽(反向全速)


// 假设 Motor_Out_Max 为之前代码中的最大PWM值
#define MIN_PWM_US 1000
#define MID_PWM_US 1500
#define MAX_PWM_US 2000
#define NO_SIGNAL_THRESHOLD 20


// 方向枚举
typedef enum {
    DIRECTION_FORWARD=0,    // 前进
    DIRECTION_BACKWARD,   // 后退
    DIRECTION_LEFT,       // 左转
    DIRECTION_RIGHT,      // 右转
    DIRECTION_STOP        // 停止
} Direction;




void MOTOR_IOInit(void);
void Time2_Configuration(void);	

void MotorInit(void);

void StopMotorL(void);

void StopMotorR(void);



#endif



