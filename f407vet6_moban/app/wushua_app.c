#include "wushua_app.h"


// ================== 1. 定义控制变量 ==================
// 请根据实际硬件修改这些值
float voltage_power_supply = 12.0f; // 实际供电电压
float voltage_limit = 2.0f;         // 开环限制电压
float velocity_limit = 20.0f;       // 最大速度限制
int   pole_pairs = 7;               // 极对数

float target_angle;//无刷电机速度

// 对齐参数
float voltage_sensor_align = 2.0f;  // 对齐时使用的微弱电压
// 运行时变量
float zero_electric_angle = 0.0f;   // 零点偏移量 (对齐后自动获取)

// 运行时变量
float shaft_angle = 0.0f;           
unsigned long open_loop_timestamp = 0; // 上一次调用的时间戳(us)

// 数学常量
#define _PI 3.14159265359f
#define _PI_2 1.57079632679f
#define _PI_3 1.0471975512f
#define _3PI_2 4.71238898038f
#define _SQRT3 1.73205080757f

// ================== 2. 数学辅助函数 ==================
float _normalizeAngle(float angle){
  float a = fmod(angle, 2*_PI);
  return a >= 0 ? a : (a + 2*_PI);
}

float electricalAngle(float shaft_angle, int pole_pairs) {
  return _normalizeAngle(shaft_angle * pole_pairs);
}

// 获取校准后的电角度 (FOC核心)
// 修改后 (修复代码)：加入 sensor_direction 乘法
float _electricalAngle(float shaft_angle, int pole_pairs) {
  // 必须乘以检测到的方向 (1 或 -1)，否则 CCW 的电机会锁死
  return _normalizeAngle((shaft_angle * sensor_direction * pole_pairs) - zero_electric_angle);
}
// ================== 3. SVPWM 电压输出函数 ==================
// (保持之前的逻辑不变，直接调用你的 Set_MOTOR1_Duty)
void setPhaseVoltage(float Uq, float Ud, float angle_el) {
    float Uout;
    uint32_t sector;
    float T0, T1, T2;
    float Ta, Tb, Tc;

    if (Uq > voltage_power_supply) Uq = voltage_power_supply;
    if (Uq < -voltage_power_supply) Uq = -voltage_power_supply;

    if (Ud) { 
        Uout = sqrt(Ud*Ud + Uq*Uq) / voltage_power_supply;
        angle_el = _normalizeAngle(angle_el + atan2(Uq, Ud));
    } else {
        Uout = Uq / voltage_power_supply;
        angle_el = _normalizeAngle(angle_el + _PI_2);
    }

    sector = (angle_el / _PI_3) + 1;
    T1 = _SQRT3 * sinf(sector * _PI_3 - angle_el) * Uout;
    T2 = _SQRT3 * sinf(angle_el - (sector - 1.0f) * _PI_3) * Uout;
    T0 = 1 - T1 - T2;

    switch (sector) {
        case 1: Ta = T1 + T2 + T0/2; Tb = T2 + T0/2;      Tc = T0/2; break;
        case 2: Ta = T1 + T0/2;      Tb = T1 + T2 + T0/2; Tc = T0/2; break;
        case 3: Ta = T0/2;           Tb = T1 + T2 + T0/2; Tc = T2 + T0/2; break;
        case 4: Ta = T0/2;           Tb = T1 + T0/2;      Tc = T1 + T2 + T0/2; break;
        case 5: Ta = T2 + T0/2;      Tb = T0/2;           Tc = T1 + T2 + T0/2; break;
        case 6: Ta = T1 + T2 + T0/2; Tb = T0/2;           Tc = T1 + T0/2; break;
        default: Ta = 0; Tb = 0; Tc = 0;
    }

    Set_MOTOR1_Duty(MOTOR1_CHANNEL_U, Ta * 100.0f);
    Set_MOTOR1_Duty(MOTOR1_CHANNEL_V, Tb * 100.0f);
    Set_MOTOR1_Duty(MOTOR1_CHANNEL_W, Tc * 100.0f);
}


// ================== 4. 移植后的 Motor_Pre_Init (对应 Motor_init) ==================
void Motor_Pre_Init(void)
{
    my_printf(&huart1, "MOT: Pre-Init (Hardware Enable)...\r\n");

    // 1. 检查电压限制防止过大
    if(voltage_sensor_align > voltage_limit) {
        voltage_sensor_align = voltage_limit;
    }

    // 2. 使能驱动器 (M1_Enable)
    // [重要]：这里必须填入你实际的 GPIO 操作
    // 例如：HAL_GPIO_WritePin(GPIOB, GPIO_PIN_5, GPIO_PIN_SET); 
    my_printf(&huart1, "MOT: Driver Enabled.\r\n");
    
    // 给一点时间让驱动芯片唤醒
    HAL_Delay(10); 
}

// ================== 5. 移植后的 Motor_Init_FOC (对应 Motor_initFOC) ==================


int8_t sensor_direction = CW;

int alignSensor(void)
{
	long i;
    float angle;
    float mid_angle, end_angle;
    float moved;
    
    my_printf(&huart1, "MOT: Align sensor.\r\n");
    
    // 1. 向前移动一个电角度周期
    for(i = 0; i <= 500; i++)
    {
        angle = _3PI_2 + _2PI * i / 500.0f;
        setPhaseVoltage(voltage_sensor_align, 0, angle);
        HAL_Delay(2);
    }
    
    AS5600_I2C_Sensor_update(&encoder1);
    mid_angle = AS5600_I2C_getSensorAngle(&encoder1);
    
    // 2. 向后移动回原点
    for(i = 500; i >= 0; i--) 
    {
        angle = _3PI_2 + _2PI * i / 500.0f;
        setPhaseVoltage(voltage_sensor_align, 0, angle);
        HAL_Delay(2);
    }
    
    AS5600_I2C_Sensor_update(&encoder1);
    end_angle = AS5600_I2C_getSensorAngle(&encoder1);
    
    setPhaseVoltage(0, 0, 0);
    HAL_Delay(200);
    
    my_printf(&huart1, "mid_angle=%.4f\r\n", mid_angle);
    my_printf(&huart1, "end_angle=%.4f\r\n", end_angle);
    
    // ================== [核心修改开始] ==================
    // 解决过零点问题：计算圆周上的最短距离
    float d_angle = mid_angle - end_angle;
    // 将差值限制在 -PI 到 +PI 之间
    if (d_angle > _PI) d_angle -= _2PI;
    if (d_angle < -_PI) d_angle += _2PI;
    
    moved = fabs(d_angle); // 取绝对值作为移动量
    // ================== [核心修改结束] ==================

    if ((mid_angle == end_angle) || (moved < 0.02f)) 
    {
        my_printf(&huart1, "MOT: Failed movement.\r\n");
        setPhaseVoltage(0, 0, 0); 
        return 0; 
    }
    // 方向判断也建议优化，依靠 d_angle 的正负
    else if (d_angle < 0) // mid < end (考虑了过零)
    {
        my_printf(&huart1, "MOT: sensor_direction==CCW\r\n");
        sensor_direction = CCW;
    }
    else
    {
        my_printf(&huart1, "MOT: sensor_direction==CW\r\n");
        sensor_direction = CW;
    }
    
    // PP check
    my_printf(&huart1, "MOT: PP check: ");
    if (fabs(moved * pole_pairs - _2PI) > 0.5f)  
    {
        my_printf(&huart1, "fail - estimated pp:");
        int pole_pairs = (int)(_2PI / moved + 0.5f);
        my_printf(&huart1, "%d\r\n", pole_pairs);
        // 这里可以选择是否 return 0，如果你确定你的极对数是对的，可以忽略报错
    }
    else
    {
        my_printf(&huart1, "OK!\r\n");
    }
    
    // 计算零点
    setPhaseVoltage(voltage_sensor_align, 0, _3PI_2); 
    HAL_Delay(700);
    
    AS5600_I2C_Sensor_update(&encoder1);
    float current_angle = AS5600_I2C_getSensorAngle(&encoder1);
    
    zero_electric_angle = _normalizeAngle((current_angle * sensor_direction * pole_pairs) - _3PI_2);
    
    HAL_Delay(20);
    my_printf(&huart1, "MOT: Zero elec. angle: %.4f\r\n", zero_electric_angle);
    
    setPhaseVoltage(0, 0, 0);
    HAL_Delay(200);
    
    return 1;
}

// ================== 5. 更新后的初始化函数 ==================
void Motor_Init_FOC(void) {
    
    // 1. 执行传感器对齐和参数检测
    if(alignSensor() == 0) {
        my_printf(&huart1, "MOT: Init Failed!\r\n");
        while(1); // 初始化失败，死循环卡住，或者做其他错误处理
    }

    // 2. 初始化传感器状态 (获取初始速度/角度)
    my_printf(&huart1, "MOT: Init Sensor State...\r\n");
    AS5600_I2C_Sensor_init(&encoder1);
    
    HAL_Delay(5);
    AS5600_I2C_Sensor_update(&encoder1);
    
    // 3. 初始化 PID
    PID_Init(&pid_motor1, 0.2f, 2.0f, voltage_power_supply, 100.0f);
    // [新增] 暴力修正测试：如果感觉一格一格的，尝试给零点加 PI
    zero_electric_angle += _PI; 
    zero_electric_angle = _normalizeAngle(zero_electric_angle); // 归一化
    
		
		
    my_printf(&huart1, "MOT: FOC Ready.\r\n");

    // 稍微延时，让电压稳定
    HAL_Delay(500);
		
}


// ================== 4. 开环速度控制函数 (使用 DWT) ==================
float velocityOpenloop(float target_velocity) {
    // [关键修改] 使用你的库提供的 _micros() 获取当前微秒数
    unsigned long now_us = _micros(); 
    
    float Ts; // 采样周期(秒)

    if(open_loop_timestamp == 0){
        // 第一次运行初始化
        Ts = 0.001f; 
        open_loop_timestamp = now_us;
    } else {
        // 计算时间差。
        // 由于是 unsigned long 相减，即使 now_us 溢出回绕，结果也是正确的 (只要间隔不超过 70分钟)
        Ts = (float)(now_us - open_loop_timestamp) * 1e-6f; // 转换为秒
        
        open_loop_timestamp = now_us; // 更新时间戳
    }

    // 异常保护：如果任务被阻塞太久(>0.5秒)，重置Ts，防止电机飞转
    if(Ts <= 0 || Ts > 0.5f) Ts = 0.001f;

    // 计算新角度：新角度 = 旧角度 + 角速度 * 时间
    shaft_angle = _normalizeAngle(shaft_angle + target_velocity * Ts);

    // 设定输出电压
    float Uq = voltage_limit;

    // 执行 SVPWM
    setPhaseVoltage(Uq, 0, electricalAngle(shaft_angle, pole_pairs));

    return Uq;
}

// =================================================================
// 新增：完整的闭环 FOC 周期函数 (需放在定时器中断中调用)
// =================================================================
//void Motor_Loop_FOC_Velocity(float target_velocity) {
//    // 1. 读取传感器角度 (这一步必须最先做，保证角度最新)
//    // Sensor_return 会更新 full_rotations 和当前角度
//    float current_shaft_angle = AS5600_I2C_Sensor_return(&encoder1); 
//    
//    // 如果读取失败(比如I2C报错)，直接返回，不更新PWM，防止暴走
//    // (AS5600库若返回NAN处理需要自行添加，这里假设返回正常值)

//    // 2. 获取并计算速度
//    float current_velocity = AS5600_I2C_Sensor_getVelocity(&encoder1);
//    
//    // 3. 速度低通滤波 (非常重要，因为微分噪音大)
//    // 假设你有一个简单的滤波函数，如果没有，可以用简单的加权平均
//    // current_velocity = LPF_Update(&lpf1, current_velocity); 
//    // 这里简单演示一阶滤波:
//    static float velocity_filtered = 0.0f;
//    float alpha = 0.2f; // 滤波系数
//    velocity_filtered = alpha * current_velocity + (1.0f - alpha) * velocity_filtered;

//    // 4. PID 计算
//    // 误差 = 目标 - 实际
//    float error = target_velocity - velocity_filtered;
//    
//    // 计算需要的电流/电压分量 Uq (力矩分量)
//    float Uq = PID_velocity(&pid_motor1, error);
//    
//    // 5. 计算电角度 (用于 SVPWM)
//    // 必须使用刚才读到的 current_shaft_angle
//    float angle_el = _electricalAngle(current_shaft_angle, pole_pairs);

//    // 6. 设置电压 (SVPWM)
//    // 速度模式下，Ud 通常设为 0
//    setPhaseVoltage(Uq, 0, angle_el);
//}

float shaft_velocity;
float shaft_velocity_sp;
float current_sp;
float voltage_v,voltage_d;
float electrical_angle;


void move(float new_target)
{
	shaft_velocity = AS5600_I2C_Sensor_getVelocity(&encoder1);
	shaft_velocity = LPF_Update(&lpf1,shaft_velocity);
	// velocity set point
  shaft_velocity_sp = new_target;
  // calculate the torque command
  current_sp = PID_velocity(&pid_motor1,shaft_velocity_sp - shaft_velocity); // if current/foc_current torque controlgrr
  
	//my_printf(&huart1, "P:%.2f\r\n",current_sp);
	// if torque controlled through voltage control 
  voltage_v = current_sp;  // use voltage if phase-resistance not provided
  voltage_d = 0;


}


void loopFOC(void)
{
	
	shaft_angle = AS5600_I2C_Sensor_return(&encoder1);// shaft angle
	electrical_angle = _electricalAngle(shaft_angle, pole_pairs);// electrical angle - need shaftAngle to be called first

	// set the phase voltage - FOC heart function :)
  setPhaseVoltage(voltage_v, voltage_d, electrical_angle);
}


