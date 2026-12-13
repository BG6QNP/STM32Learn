#ifndef BOARD_H
#define BOARD_H

#include "stm32f1xx_hal.h"

/* 板级 I2C 句柄：I2C1 接 MPU6050，I2C2 接 OLED */
extern I2C_HandleTypeDef hi2c1;
extern I2C_HandleTypeDef hi2c2;

/* 初始化时钟、GPIO、I2C1/I2C2 和 OLED */
void Board_Init(void);

/* 翻转 PC13 板载 LED（低电平点亮） */
void Board_LedToggle(void);

#endif /* BOARD_H */
