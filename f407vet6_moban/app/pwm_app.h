#ifndef __pwm_app_H
#define __pwm_app_H

#include "bsp_system.h"

// 定义通道映射，方便修改
#define MOTOR1_TIM           htim1
#define MOTOR2_TIM           htim4


#define MOTOR1_CHANNEL_U           TIM_CHANNEL_2
#define MOTOR1_CHANNEL_V           TIM_CHANNEL_3
#define MOTOR1_CHANNEL_W           TIM_CHANNEL_4

#define MOTOR2_CHANNEL_U           TIM_CHANNEL_1
#define MOTOR2_CHANNEL_V           TIM_CHANNEL_2
#define MOTOR2_CHANNEL_W           TIM_CHANNEL_3

void PWM_Init_All(void);

void Set_MOTOR1_Compare(uint32_t Channel, uint32_t CompareValue);

void Stop_MOTOR1_Phase(uint32_t Channel);
void Stop_MOTOR2_Phase(uint32_t Channel);
void Set_MOTOR1_Duty(uint32_t Channel, float DutyCycle);
void Set_MOTOR2_Duty(uint32_t Channel, float DutyCycle);


#endif

