#ifndef __LOW_LVBO_APP_H
#define __LOW_LVBO_APP_H

#include "main.h" // 包含 DWT 定义和其他类型定义

typedef struct {
    float Tf;              // 滤波时间常数 (Time constant)
    float y_prev;          // 上一次的输出值
    uint32_t timestamp_prev; // 上一次的时间戳
} LowPassFilter;

// 初始化滤波器
void LPF_Init(LowPassFilter* lpf, float time_constant);

// 滤波计算函数
float LPF_Update(LowPassFilter* lpf, float x);

extern LowPassFilter lpf1;
extern LowPassFilter lpf2;

#endif

