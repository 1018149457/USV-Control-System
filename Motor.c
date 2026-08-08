#include "Motor.h"
#include "LED.h"
#include "system_clock.h"
#include "drv_RF24L01.h"

// 连续检测到0值的计数器
static uint8_t zeroCounter = 0;
// 判定遥控器未连接的阈值

// 优化映射函数，确保输出在1000-2000us范围内
int16_t mapPWMToUs(int16_t pwm) {
    int16_t result;
    if (pwm > 0) {
        result = (int16_t)(MID_PWM_US + (pwm / 100.0) * (MAX_PWM_US - MID_PWM_US));
    } else if (pwm < 0) {
        result = (int16_t)(MID_PWM_US + (pwm / 100.0) * (MID_PWM_US - MIN_PWM_US));
    } else {
        result = MID_PWM_US; // 简化0值处理，直接返回中间值
    }
    
    // 强制限制在1000-2000us范围
    if (result < MIN_PWM_US) {
        result = MIN_PWM_US;
    } else if (result > MAX_PWM_US) {
        result = MAX_PWM_US;
    }
    return result;
}

/**
 * 电机控制函数 - 根据摇杆数据控制左右电机PWM值
 * 输入范围:
 *   UpDown: 0(顶) - 51(中) - 100(底)
 *   LeftRight: 0(左) - 49(中) - 100(右)
 * 输出范围:
 *   leftPWM/rightPWM: -100(反向最大) - 0(停止) - 100(正向最大)
 */
void ControlMotors(void) {
    
    //printf("UpDown: %3d, LeftRight: %3d\r\n", joystick.updown, joystick.leftright);
			JoystickData joyData;
            joyData = NRF24_GetJoystickData();
	 printf("Joystick: updown=%d, leftright=%d\r\n", 
                   joyData.updown, joyData.leftright);
	// 检测遥控器是否未连接（持续输出0）
    if (joyData.updown == 0 && joyData.leftright == 0) {
        zeroCounter++;
        if (zeroCounter >= NO_SIGNAL_THRESHOLD) {
            printf("警告: 遥控器未连接或信号丢失\r\n");
            // 强制电机停止
			StopMotorL();
            StopMotorR();
            //printf("电机控制: 左电机停止(1500us), 右电机停止(1500us)\r\n");
            return;
        }
    } else {
        zeroCounter = 0; // 有有效信号，重置计数器
		
    }
    
	
	
    // 精确的中位值校准
    const float UP_DOWN_MID = 50.0f;
    const float LEFT_RIGHT_MID = 49.0f;
    
    // 微调系数，用于消除中位值误差
    const float LEFT_OFFSET = 0.0f;  // 左电机微调
    const float RIGHT_OFFSET = 0.0f; // 右电机微调
    
    int16_t forward_backward = 0;
    int16_t left_right = 0;
    int16_t leftPWM = 0;
    int16_t rightPWM = 0;
    
    // 修正后的前后方向值计算 (从 -100 到 +100)
    // 摇杆在顶部(0)时为+100，底部(100)时为-100，中间(51)时为0
    forward_backward = (int16_t)((UP_DOWN_MID - joyData.updown) * 2.0f + 0.5f);
    
    // 修正后的左右方向值计算 (从 -100 到 +100)
    // 摇杆在最左(0)时为-100，最右(100)时为+100，中间(49)时为0
    left_right = (int16_t)((joyData.leftright - LEFT_RIGHT_MID) * 2.0f + 0.5f);
	
    
    // 计算左右电机PWM值
    leftPWM = (int16_t)((forward_backward - left_right / 2.0f - LEFT_OFFSET));
    rightPWM = (int16_t)((forward_backward + left_right / 2.0f - RIGHT_OFFSET));
    
    const int16_t MAX_PWM = 100;  // 最大PWM值
    if (leftPWM > MAX_PWM) leftPWM = MAX_PWM;
    if (leftPWM < -MAX_PWM) leftPWM = -MAX_PWM;
    if (rightPWM > MAX_PWM) rightPWM = MAX_PWM;
    if (rightPWM < -MAX_PWM) rightPWM = -MAX_PWM;

    // 小死区处理，消除微小抖动
    if (abs(leftPWM) < 1) leftPWM = 0;
    if (abs(rightPWM) < 1) rightPWM = 0;
    
    // 将PWM值映射到时间范围
    int16_t leftPWMUs = mapPWMToUs(leftPWM);
    int16_t rightPWMUs = mapPWMToUs(rightPWM);
    
	//printf("PWM计算: 左PWM=%4d (%4dus), 右PWM=%4d (%4dus)\r\n",leftPWM, leftPWMUs, rightPWM, rightPWMUs); 

   
	// 检查PWM是否超出安全范围，超出则停止电机
if (leftPWMUs < MIN_PWM_US || leftPWMUs > MAX_PWM_US || 
    rightPWMUs < MIN_PWM_US || rightPWMUs > MAX_PWM_US) {
    // 任意电机PWM值异常，停止所有电机
    StopMotorL();
    StopMotorR();
} else {
    // 正常范围，设置电机输出
    TIM_SetCompare1(TIM2, leftPWMUs);
    TIM_SetCompare2(TIM2, leftPWMUs);
    TIM_SetCompare3(TIM2, rightPWMUs);
    TIM_SetCompare4(TIM2, rightPWMUs);
}
}

	


/***********************************************************************************************************
* 函数名称: MOTOR_IOInit()
* 输入参数: 无
* 输出参数: 无
*
* 功    能: 电机输出端口初始化，设置为特殊功能输出状态
*
* 作    者: Lizhijian
************************************************************************************************************/
void MOTOR_IOInit(void)
{
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA, ENABLE);
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOB, ENABLE);
	
	GPIO_InitTypeDef  GPIO_InitStructure;
	
	// TIM2 io-mode
	
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF;          // 复用功能
    GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;        // 推挽输出
	GPIO_InitStructure.GPIO_Pin = GL1_PIN | GL2_PIN | GL3_PIN | GL4_PIN; //左电机
	GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_NOPULL;          // 无
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_100MHz;     // 速度50MHz
    GPIO_Init(MOTOR_L_GPIO_PORT, &GPIO_InitStructure);

	
	
	GPIO_PinAFConfig(GPIOA, GPIO_PinSource0, GPIO_AF_TIM2);
    GPIO_PinAFConfig(GPIOA, GPIO_PinSource1, GPIO_AF_TIM2);
    GPIO_PinAFConfig(GPIOA, GPIO_PinSource2, GPIO_AF_TIM2);
    GPIO_PinAFConfig(GPIOA, GPIO_PinSource3, GPIO_AF_TIM2);
	
	
	
}

/***********************************************************************************************************
* 函数名称: Time2_Configuration()
* 输入参数: 无
* 输出参数: 无
*
* 功    能: 定时器2初始化，控制左边电机
*
* 作    者: Lizhijian
************************************************************************************************************/
void Time2_Configuration(void)														 										//定时器2控制左边电机
{
	
	

	TIM_TimeBaseInitTypeDef  TIM_TimeBaseStructure;
	TIM_OCInitTypeDef  TIM_OCInitStructure;  
	
	 RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM2, ENABLE);	
    // TIM2 时基配置（定时器计数频率 = 84MHz / (83 + 1) = 84MHz / 84 = 1MHz   PWM 周期 = (ARR + 1) × 分辨率 = 20000 × 1μs = 20ms  分辨率 = 1 / 定时器计数频率 = 1 / 20000  占空比：CCR/(ARR+1)=1500/）
	
	
    TIM_TimeBaseStructure.TIM_Period =PWM_PERIOD - 1;  //ARR //定时器计数的最大值,PWM输出频率，计数周期为  ARR=20000-1  
    TIM_TimeBaseStructure.TIM_Prescaler = 84 - 1;    //PSC         //内部时钟CK_INT经4分频后，得到定时时钟CK_CNT  PSC=168
    TIM_TimeBaseStructure.TIM_ClockDivision = TIM_CKD_DIV1;   //采样分频，分频系数为1
    TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up; //向上计数
    TIM_TimeBaseInit(TIM2, &TIM_TimeBaseStructure);

   // PWM模式配置: 通道1 PA0
	        //结构体赋初始值
    TIM_OCInitStructure.TIM_OCMode = TIM_OCMode_PWM1;   //PWM1模式，当TIMx_CNT < TIMx_CCR时，REF输出电平有效.IMx_CNT>=TIMx_CCR时REF输出电平无效
    TIM_OCInitStructure.TIM_Pulse = 0;                  // 初始脉宽
    TIM_OCInitStructure.TIM_OutputState = TIM_OutputState_Enable;  //输出状态使能	
    TIM_OCInitStructure.TIM_OCPolarity = TIM_OCPolarity_High;      //NMOS管，输出引脚为低电平时导通
    TIM_OC1Init(TIM2, &TIM_OCInitStructure);
    TIM_OC1PreloadConfig(TIM2, TIM_OCPreload_Enable);

    // PWM模式配置: 通道2 PA1
	
    TIM_OCInitStructure.TIM_OCMode = TIM_OCMode_PWM1;
	TIM_OCInitStructure.TIM_Pulse = 0;                  // 初始脉宽
    TIM_OCInitStructure.TIM_OutputState = TIM_OutputState_Enable;
    TIM_OCInitStructure.TIM_OCPolarity = TIM_OCPolarity_High;
    TIM_OC2Init(TIM2, &TIM_OCInitStructure);
    TIM_OC2PreloadConfig(TIM2, TIM_OCPreload_Enable);

    // PWM模式配置: 通道3 PA2

    TIM_OCInitStructure.TIM_OCMode = TIM_OCMode_PWM1;
    TIM_OCInitStructure.TIM_Pulse = 0;                  // 初始脉宽
    TIM_OCInitStructure.TIM_OutputState = TIM_OutputState_Enable;
    TIM_OCInitStructure.TIM_OCPolarity = TIM_OCPolarity_High;
    TIM_OC3Init(TIM2, &TIM_OCInitStructure);
    TIM_OC3PreloadConfig(TIM2, TIM_OCPreload_Enable);

    // PWM模式配置: 通道4 PA3
	
    TIM_OCInitStructure.TIM_OCMode = TIM_OCMode_PWM1;
	TIM_OCInitStructure.TIM_Pulse = 0;                  // 初始脉宽
    TIM_OCInitStructure.TIM_OutputState = TIM_OutputState_Enable;
    TIM_OCInitStructure.TIM_OCPolarity = TIM_OCPolarity_High;
    TIM_OC4Init(TIM2, &TIM_OCInitStructure);
    TIM_OC4PreloadConfig(TIM2, TIM_OCPreload_Enable);

     TIM_ARRPreloadConfig(TIM2, ENABLE);

    // 使能定时器2
    TIM_Cmd(TIM2, ENABLE);
		
   

}


/***********************************************************************************************************
* 函数名称: MotorInit()
* 输入参数: 无
* 输出参数: 无
*
* 功    能: 电机控制端口初始化;电调解锁
*
* 作    者: Lizhijian
************************************************************************************************************/
void MotorInit(void)
{
	MOTOR_IOInit();
	Time2_Configuration();
	TIM_SetCompare1(TIM2, MID_PWM_US);
	TIM_SetCompare2(TIM2, MID_PWM_US);
    TIM_SetCompare3(TIM2, MID_PWM_US);
    TIM_SetCompare4(TIM2, MID_PWM_US);
	
}

void StopMotorL(void)
{
TIM_SetCompare1(TIM2,MID_PWM_US);	//PWM1    L0
TIM_SetCompare2(TIM2,MID_PWM_US);	//PWM2    L1
}
void StopMotorR(void)
{
TIM_SetCompare3(TIM2, MID_PWM_US);  //PWM3   R0
TIM_SetCompare4(TIM2, MID_PWM_US);  //PWM4   R1
}


