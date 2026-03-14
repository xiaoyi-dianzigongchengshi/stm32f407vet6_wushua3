#ifndef __oled_app_H
#define __oled_app_H


#include "bsp_system.h"
#include "u8g2.h"

extern u8g2_t u8g2;

uint8_t u8g2_gpio_and_delay_stm32(u8x8_t *u8x8, uint8_t msg, uint8_t arg_int, void *arg_ptr);
uint8_t u8x8_byte_hw_i2c(u8x8_t *u8x8, uint8_t msg, uint8_t arg_int, void *arg_ptr);

void oled_proc(void);


#endif

