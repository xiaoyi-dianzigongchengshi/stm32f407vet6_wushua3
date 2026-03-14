#ifndef __bsp_system_H
#define __bsp_system_H

#include "main.h"
#include "string.h"
#include "stdio.h"
#include "stdarg.h"
#include <stdlib.h> 
#include <math.h>

#include "scheduler.h"
#include "led_app.h"
#include "oled_app.h"
#include "key_app.h"
#include "uart_app.h"
#include "usart.h"


#include "pwm_app.h"
#include "wushua_app.h"
#include "dwt_time_app.h"
#include "as5600_app.h"
#include "low_lvbo_app.h"
#include "PID.h"

#include "DFOC.h"
//=================u8g2====================

#include "u8g2.h"
#include "i2c.h"

//=========================================

//================ebtn=====================

#include "ebtn_app.h"
#include "ebtn.h" 

//=========================================
extern UART_HandleTypeDef huart1;

extern UART_HandleTypeDef huart5;
extern TIM_HandleTypeDef htim4;
extern TIM_HandleTypeDef htim9;
extern TIM_HandleTypeDef htim2;
extern TIM_HandleTypeDef htim1;
extern uint8_t uart_rx_buff[512];
extern uint8_t uart5_rx_buff[512];
extern uint16_t uart_rx_index;
extern uint32_t uart_rx_time;

extern uint8_t value2;
extern float voltage_limit;
extern float velocity_limit;
extern float shaft_angle;
extern float angle1;
extern float angle2;
extern float speed1;
extern float speed2;
extern float speed3;
extern float speed_wushua;

extern float zero_electric_angle;   // 零点偏移量 (对齐后自动获取)



#endif

