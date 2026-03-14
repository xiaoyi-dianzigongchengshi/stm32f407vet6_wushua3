#include "pid.h"


// 1. 定义两个 PID 对象
PID_Controller pid_motor1;
PID_Controller pid_motor2;

// 内部辅助函数
static float _constrain(float amt, float low, float high) {
    if (amt < low) return low;
    else if (amt > high) return high;
    else return amt;
}

// 初始化函数：清空状态，设置参数
void PID_Init(PID_Controller *pid, float p, float i, float limit, float ramp) {
    pid->P = p;
    pid->I = i;
    pid->voltage_limit = limit;
    pid->ramp_limit = ramp;
    
    // 清空历史状态
    pid->integral_prev = 0.0f;
    pid->error_prev = 0.0f;
    pid->output_prev = 0.0f;
    pid->timestamp_prev = DWT_Get_Microsecond();
}

// 计算函数
float PID_velocity(PID_Controller *pid, float error)
{
    unsigned long now_us;
    float Ts;
    float proportional, integral, output;
    float output_rate;
    
    // 1. 获取时间
    now_us = DWT_Get_Microsecond();
    
    // 2. 计算 Ts (自动处理溢出)
    unsigned long delta_us = now_us - pid->timestamp_prev;
    Ts = (float)delta_us * 1e-6f;
    
    // 更新时间戳
    pid->timestamp_prev = now_us;
    
    // 异常时间处理
    if(Ts <= 0.0f || Ts > 0.5f) Ts = 1e-3f;
    
    // --- PID 计算 ---
    
    // 比例项
    proportional = pid->P * error;
    
    // 积分项 (Tustin transform)
    // 使用 pid->integral_prev 等成员变量
    integral = pid->integral_prev + pid->I * Ts * 0.5f * (error + pid->error_prev);
    
    // 积分限幅
    integral = _constrain(integral, -pid->voltage_limit, pid->voltage_limit);
    
    // 合并
    output = proportional + integral;
    
    // 输出限幅
    output = _constrain(output, -pid->voltage_limit, pid->voltage_limit);
    
    // --- 斜率限制 (Ramp / Acceleration Limit) ---
    output_rate = (output - pid->output_prev) / Ts;
    
    if(output_rate > pid->ramp_limit) 
        output = pid->output_prev + pid->ramp_limit * Ts;
    else if(output_rate < -pid->ramp_limit) 
        output = pid->output_prev - pid->ramp_limit * Ts;
    
    // --- 保存状态供下一次使用 ---
    pid->integral_prev = integral;
    pid->output_prev = output;
    pid->error_prev = error;
    
    return output;
}


