#include "low_lvbo_app.h"


LowPassFilter lpf1;
LowPassFilter lpf2;

// 初始化
void LPF_Init(LowPassFilter* lpf, float time_constant)
{
    lpf->Tf = time_constant;
    lpf->y_prev = 0.0f;
    lpf->timestamp_prev = DWT_Get_Microsecond();
}

// 滤波更新
float LPF_Update(LowPassFilter* lpf, float x)
{
    uint32_t timestamp_now = DWT_Get_Microsecond();
    float dt = 0.0f;

    // 计算 dt (处理 DWT 溢出)
    if (timestamp_now < lpf->timestamp_prev) {
        uint32_t us_diff = 0xFFFFFFFF - lpf->timestamp_prev + timestamp_now;
        dt = (float)us_diff / 1000000.0f;
    } else {
        uint32_t us_diff = timestamp_now - lpf->timestamp_prev;
        dt = (float)us_diff / 1000000.0f;
    }

    // 1. 处理异常时间间隔 (防止除以0或负数)
    if (dt <= 0.0f) dt = 1e-4f; // 给一个极小值避免错误

    // 2. 只有当时间间隔真的非常大(比如超过0.5秒)才重置，
    //    普通的 10ms-20ms 循环不应该重置滤波器。
    if (dt > 0.5f) 
    {
        lpf->y_prev = x;
        lpf->timestamp_prev = timestamp_now;
        return x;
    }

    // 3. 计算滤波系数 alpha
    // 公式: y = alpha * y_prev + (1 - alpha) * x
    // alpha = Tf / (Tf + dt)
    float alpha = lpf->Tf / (lpf->Tf + dt);
    float y = alpha * lpf->y_prev + (1.0f - alpha) * x;

    // 4. 更新状态
    lpf->y_prev = y;
    lpf->timestamp_prev = timestamp_now;

    return y;
}