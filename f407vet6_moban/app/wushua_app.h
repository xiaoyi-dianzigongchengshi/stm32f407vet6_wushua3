#ifndef __wushua_app_H
#define __wushua_app_H

#include "bsp_system.h"


// --- 新增方向定义 ---
#define CW  1
#define CCW -1
#define UNKNOWN 0
// 声明外部变量（如果在 main 中需要用到）
extern int8_t sensor_direction;
// 声明外部依赖，方便在此处引用，或确保在c文件中引用
// 也可以不写在这里，直接在C文件中include
void Motor_Pre_Init(void);
float velocityOpenloop(float target_velocity);
void Motor_Init_FOC(void);


// 新增：自动对齐函数
int alignSensor(void);

// 新增：闭环速度控制函数
void Motor_Loop_FOC_Velocity(float target_velocity);

void move(float new_target);
void loopFOC(void);
	
#endif

