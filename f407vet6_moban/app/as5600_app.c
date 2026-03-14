#include "as5600_app.h"

// 移除全局定义的 AS5600_I2C as5600; 因为我们需要在 main 中定义多个

// 1. 定义两个编码器对象
AS5600_I2C encoder1;
AS5600_I2C encoder2;

// 全局变量用于观察结果
float angle1 = 0.0f;
float angle2 = 0.0f;
float speed1 = 0.0f;
float speed2 = 0.0f;
float speed3 = 0.0f;


#define _powtwo(n) (1 << (n))

AS5600_I2CConfig_s AS5600_I2C_Config = {
    .chip_address   = 0x36,
    .bit_resolution = 12,
    .angle_register = 0x0C,
    .data_start_bit = 11
};

// Init函数基本不变，因为它们本来就用了指针
void AS5600_I2C_Init(AS5600_I2C* dev, uint8_t _chip_address, int _bit_resolution, 
                     uint8_t _angle_register_msb, int _msb_bits_used) {
    dev->chip_address = _chip_address;
    dev->angle_register_msb = _angle_register_msb;
    dev->cpr = _powtwo(_bit_resolution);
    dev->lsb_used = _bit_resolution - _msb_bits_used;
    dev->lsb_mask = (uint8_t)((2 << dev->lsb_used) - 1);
    dev->msb_mask = (uint8_t)((2 << _msb_bits_used) - 1);
    dev->hi2c1 = NULL;
    dev->currWireError = 0;
    dev->sensor.initialized = 0;
}

void AS5600_I2C_Init_Config(AS5600_I2C* dev, AS5600_I2CConfig_s config) {
    dev->chip_address = config.chip_address;
    dev->angle_register_msb = config.angle_register;
    dev->cpr = _powtwo(config.bit_resolution);
    int bits_used_msb = config.data_start_bit - 7;
    dev->lsb_used = config.bit_resolution - bits_used_msb;
    dev->lsb_mask = (uint8_t)((2 << dev->lsb_used) - 1);
    dev->msb_mask = (uint8_t)((2 << bits_used_msb) - 1);
    dev->hi2c1 = NULL;
    dev->currWireError = 0;
    dev->sensor.initialized = 0;
}

void AS5600_I2C_Init_HW(AS5600_I2C* dev, I2C_HandleTypeDef* hi2c1) {
    dev->hi2c1 = hi2c1; // 这里的 hi2c1 决定了该对象使用哪个 I2C 总线
    dev->sensor.initialized = 1;
}

// --- 以下函数全部修改为使用 dev 指针 ---

float AS5600_I2C_getSensorAngle(AS5600_I2C* dev) {
    // 传入 dev 到 getRawCount
    return (AS5600_I2C_getRawCount(dev) / (float)dev->cpr) * _2PI;
}

int AS5600_I2C_getRawCount(AS5600_I2C* dev) {
    // 传入 dev 到 read
    return AS5600_I2C_read(dev, dev->angle_register_msb);
}

int AS5600_I2C_read(AS5600_I2C* dev, uint8_t angle_reg_msb) {
    uint8_t buffer[2];
    HAL_StatusTypeDef status;
    
    // 使用 dev->hi2c1 而不是全局变量
    status = HAL_I2C_Mem_Read(dev->hi2c1, (dev->chip_address << 1), 
                              angle_reg_msb, I2C_MEMADD_SIZE_8BIT, 
                              buffer, 2, 10);
    
    if (status != HAL_OK) {
        dev->currWireError = status;
        return -1;
    }
    
    return (int)((buffer[0] << 8) | buffer[1]);
}

void AS5600_I2C_Sensor_update(AS5600_I2C* dev) {
    if (!dev->sensor.initialized) return;

    float val = AS5600_I2C_getSensorAngle(dev); // 传入 dev
    if (val < 0) return;

    dev->sensor.angle_prev_ts = _micros();
    float d_angle = val - dev->sensor.angle_prev;

    if (fabsf(d_angle) > (0.8f * _2PI)) {
        dev->sensor.full_rotations += (d_angle > 0) ? -1 : 1;
    }

    dev->sensor.angle_prev = val;
}

float AS5600_I2C_Sensor_return(AS5600_I2C* dev) {
    if (!dev->sensor.initialized) return NAN;

    float current_angle = AS5600_I2C_getSensorAngle(dev); // 传入 dev
    if (current_angle < 0) return NAN;

    float angle_diff = current_angle - dev->sensor.angle_prev;

    if (fabsf(angle_diff) > (0.8f * _2PI)) {
        dev->sensor.full_rotations += (angle_diff > 0) ? -1 : 1;
    }

    dev->sensor.angle_prev = current_angle;
    dev->sensor.angle_prev_ts = _micros();

    return (dev->sensor.full_rotations * _2PI) + current_angle;
}

float AS5600_I2C_Sensor_getVelocity(AS5600_I2C* dev) {
    if (!dev->sensor.initialized) return 0.0f;

    float Ts = (dev->sensor.angle_prev_ts - dev->sensor.vel_angle_prev_ts) * 1e-6f;

    if (Ts < 0.0f) {
        dev->sensor.vel_angle_prev = dev->sensor.angle_prev;
        dev->sensor.vel_full_rotations = dev->sensor.full_rotations;
        dev->sensor.vel_angle_prev_ts = dev->sensor.angle_prev_ts;
        return dev->sensor.velocity;
    }

    if (Ts < dev->sensor.min_elapsed_time) {
        return dev->sensor.velocity;
    }

    dev->sensor.velocity = (
        (float)(dev->sensor.full_rotations - dev->sensor.vel_full_rotations) * _2PI +
        (dev->sensor.angle_prev - dev->sensor.vel_angle_prev)
    ) / Ts;

    dev->sensor.vel_angle_prev = dev->sensor.angle_prev;
    dev->sensor.vel_full_rotations = dev->sensor.full_rotations;
    dev->sensor.vel_angle_prev_ts = dev->sensor.angle_prev_ts;

    return dev->sensor.velocity;
}

void AS5600_I2C_Sensor_init(AS5600_I2C* dev) {
    AS5600_I2C_getSensorAngle(dev);
    HAL_Delay(1);
    dev->sensor.vel_angle_prev = AS5600_I2C_getSensorAngle(dev);
    dev->sensor.vel_angle_prev_ts = _micros();

    HAL_Delay(1);

    AS5600_I2C_getSensorAngle(dev);
    HAL_Delay(1);
    dev->sensor.angle_prev = AS5600_I2C_getSensorAngle(dev);
    dev->sensor.angle_prev_ts = _micros();

    dev->sensor.full_rotations = 0;
    dev->sensor.vel_full_rotations = 0;
    dev->sensor.velocity = 0.0f;
    dev->sensor.min_elapsed_time = 0.001f;
    dev->sensor.initialized = 1;
}

/* I2C总线软件复位：解决从机拉死SDA问题 */
void I2C_Bus_Reset(GPIO_TypeDef* SCL_Port, uint16_t SCL_Pin, GPIO_TypeDef* SDA_Port, uint16_t SDA_Pin)
{
    // 1. 【关键修复】开启 GPIO 时钟
    // 为了防止判断麻烦，建议把可能用到的端口时钟全开了
    // 你的代码用到了 PA, PB, PC，所以把它们都使能
    if(SCL_Port == GPIOA || SDA_Port == GPIOA) __HAL_RCC_GPIOA_CLK_ENABLE();
    if(SCL_Port == GPIOB || SDA_Port == GPIOB) __HAL_RCC_GPIOB_CLK_ENABLE();
    if(SCL_Port == GPIOC || SDA_Port == GPIOC) __HAL_RCC_GPIOC_CLK_ENABLE();
    // 如果还有其他端口（如F4可能用到GPIOF等），也要在这里开启

    GPIO_InitTypeDef GPIO_InitStruct = {0};

    // 2. 配置 SCL 和 SDA 为推挽输出模式
    GPIO_InitStruct.Pin = SCL_Pin | SDA_Pin;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP; 
    GPIO_InitStruct.Pull = GPIO_NOPULL; // 甚至可以尝试 GPIO_PULLUP
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(SCL_Port, &GPIO_InitStruct);
    HAL_GPIO_Init(SDA_Port, &GPIO_InitStruct);

    // 3. 手动翻转 SCL 9次，尝试解锁
    // 先拉高 SDA 和 SCL
    HAL_GPIO_WritePin(SDA_Port, SDA_Pin, GPIO_PIN_SET);
    HAL_GPIO_WritePin(SCL_Port, SCL_Pin, GPIO_PIN_SET);
    HAL_Delay(1);

    for(int i = 0; i < 9; i++)
    {
        HAL_GPIO_WritePin(SCL_Port, SCL_Pin, GPIO_PIN_RESET);
        HAL_Delay(1); // 模拟时钟低
        HAL_GPIO_WritePin(SCL_Port, SCL_Pin, GPIO_PIN_SET);
        HAL_Delay(1); // 模拟时钟高
    }
    
    // 4. 生成 STOP 信号
    HAL_GPIO_WritePin(SCL_Port, SCL_Pin, GPIO_PIN_RESET);
    HAL_Delay(1);
    HAL_GPIO_WritePin(SDA_Port, SDA_Pin, GPIO_PIN_RESET);
    HAL_Delay(1);
    HAL_GPIO_WritePin(SCL_Port, SCL_Pin, GPIO_PIN_SET);
    HAL_Delay(1);
    HAL_GPIO_WritePin(SDA_Port, SDA_Pin, GPIO_PIN_SET);
    HAL_Delay(1);
    
    // 复位结束，引脚保持高电平，等待 HAL_I2C_Init 接管
}

void read_speed_proc(void)
{
	
//	AS5600_I2C_Sensor_update(&encoder1);
//	AS5600_I2C_Sensor_update(&encoder2);



//	
//  // 或者使用 AS5600_I2C_Sensor_return 同时获取角度并更新状态
	angle1 = AS5600_I2C_Sensor_return(&encoder1);
  angle2 = AS5600_I2C_Sensor_return(&encoder2);
////	my_printf(&huart1,"angle1: %.2f, angle2: %.2f\r\n", angle1,angle2);
//  // ----------------------
//  // 2. 获取速度 (单位: rad/s)
//  // ----------------------
  speed1 = AS5600_I2C_Sensor_getVelocity(&encoder1);
  speed2 = AS5600_I2C_Sensor_getVelocity(&encoder2);
//	
	speed3 = LPF_Update(&lpf1, speed1);
	my_printf(&huart1,"{algg}%.2f,%.2f\r\n", speed_wushua,speed3);
}
