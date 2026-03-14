#ifndef __PID_H
#define __PID_H

#include "bsp_system.h" // 根据你的芯片型号修改

typedef struct {
    // --- 参数 (Tuning Parameters) ---
    float P;
    float I;
    float voltage_limit; // 输出限幅
    float ramp_limit;    // 加速度限幅 (output_vel_ramp)

    // --- 状态 (State Variables) ---
    float integral_prev; // 上一次积分值
    float error_prev;    // 上一次误差
    float output_prev;   // 上一次输出
    unsigned long timestamp_prev; // 上一次调用的时间戳 (us)
    
} PID_Controller;

// 函数声明
void PID_Init(PID_Controller *pid, float p, float i, float limit, float ramp);
float PID_velocity(PID_Controller *pid, float error);

extern PID_Controller pid_motor1;
extern PID_Controller pid_motor2;

#endif

