#ifndef MPU6050_H
#define MPU6050_H

#include "stm32f1xx_hal.h"

typedef struct
{
    float accel_x;      /* g */
    float accel_y;      /* g */
    float accel_z;      /* g */
    float gyro_x;       /* deg/s */
    float gyro_y;       /* deg/s */
    float gyro_z;       /* deg/s */
    float temperature;  /* Celsius */
} MPU6050_Data_t;

/* 初始化 MPU6050，支持地址 0x68/0x69 */
HAL_StatusTypeDef MPU6050_Init(I2C_HandleTypeDef *hi2c);

/* 读取加速度、角速度和温度 */
HAL_StatusTypeDef MPU6050_Read(MPU6050_Data_t *data);

/* 由加速度计算俯仰角/横滚角（单位：度） */
void MPU6050_CalcAngles(const MPU6050_Data_t *data, float *pitch, float *roll);

#endif /* MPU6050_H */
