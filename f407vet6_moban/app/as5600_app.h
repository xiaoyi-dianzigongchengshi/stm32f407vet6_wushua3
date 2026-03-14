#ifndef __as5600_app_H
#define __as5600_app_H

#include "bsp_system.h" // 确保包含 HAL 库头文件 (stm32f1xx_hal.h 或 f4 等)

// ... (AS5600_I2CConfig_s 和 Sensor 结构体定义保持不变) ...

typedef struct {
    int chip_address;
    int bit_resolution;
    int angle_register;
    int data_start_bit;
} AS5600_I2CConfig_s;

typedef struct {
    uint32_t angle_prev_ts;
    float angle_prev;
    int32_t full_rotations;
    float vel_angle_prev;
    int32_t vel_full_rotations;
    uint32_t vel_angle_prev_ts;
    float velocity;
    float min_elapsed_time;
    uint8_t initialized;
} Sensor;

typedef struct {
    Sensor sensor;
    float cpr;
    uint16_t lsb_used;
    uint8_t lsb_mask;
    uint8_t msb_mask;
    uint8_t angle_register_msb;
    uint8_t chip_address;
    I2C_HandleTypeDef* hi2c1; // 关键：每个实例持有自己的I2C句柄
    uint8_t currWireError;
} AS5600_I2C;

extern AS5600_I2CConfig_s AS5600_I2C_Config;

// --- 核心修改：所有函数都增加 (AS5600_I2C* dev) 参数 ---

void AS5600_I2C_Init(AS5600_I2C* dev, uint8_t _chip_address, int _bit_resolution, uint8_t _angle_register_msb, int _msb_bits_used);
void AS5600_I2C_Init_Config(AS5600_I2C* dev, AS5600_I2CConfig_s config);
void AS5600_I2C_Init_HW(AS5600_I2C* dev, I2C_HandleTypeDef* hi2c1);

float AS5600_I2C_getSensorAngle(AS5600_I2C* dev);
float AS5600_I2C_Sensor_return(AS5600_I2C* dev);

int AS5600_I2C_getRawCount(AS5600_I2C* dev);
int AS5600_I2C_read(AS5600_I2C* dev, uint8_t angle_reg_msb);

void AS5600_I2C_Sensor_init(AS5600_I2C* dev);
float AS5600_I2C_Sensor_getVelocity(AS5600_I2C* dev);
void AS5600_I2C_Sensor_update(AS5600_I2C* dev);


extern AS5600_I2C encoder1;
extern AS5600_I2C encoder2;
	
void read_speed_proc(void);

void I2C_Bus_Reset(GPIO_TypeDef* SCL_Port, uint16_t SCL_Pin, GPIO_TypeDef* SDA_Port, uint16_t SDA_Pin);


#define _2PI  6.28318530718f

#endif

