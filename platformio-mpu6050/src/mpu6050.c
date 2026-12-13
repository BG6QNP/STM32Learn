/*
 * MPU6050 驱动（STM32 HAL，I2C）
 *
 * 支持 AD0 接 GND（0x68）或接 3.3V（0x69）。
 * 量程：加速度 ±2g，陀螺仪 ±500 deg/s。
 */

#include "mpu6050.h"
#include <math.h>

#define MPU6050_REG_SMPLRT_DIV     0x19U
#define MPU6050_REG_CONFIG         0x1AU
#define MPU6050_REG_GYRO_CONFIG    0x1BU
#define MPU6050_REG_ACCEL_CONFIG   0x1CU
#define MPU6050_REG_ACCEL_XOUT_H   0x3BU
#define MPU6050_REG_PWR_MGMT_1     0x6BU
#define MPU6050_REG_WHO_AM_I       0x75U

#define MPU6050_ACCEL_SCALE        16384.0f  /* ±2g */
#define MPU6050_GYRO_SCALE         65.5f     /* ±500 deg/s */
#define MPU6050_RAD_TO_DEG         57.2957795f

static I2C_HandleTypeDef *s_i2c;
static uint16_t s_addr;

static HAL_StatusTypeDef mpu_write_reg(uint8_t reg, uint8_t value)
{
    return HAL_I2C_Mem_Write(s_i2c, s_addr, reg, I2C_MEMADD_SIZE_8BIT,
                             &value, 1U, 100U);
}

static HAL_StatusTypeDef mpu_read_reg(uint8_t reg, uint8_t *value)
{
    return HAL_I2C_Mem_Read(s_i2c, s_addr, reg, I2C_MEMADD_SIZE_8BIT,
                            value, 1U, 100U);
}

HAL_StatusTypeDef MPU6050_Init(I2C_HandleTypeDef *hi2c)
{
    static const uint16_t addresses[] = {(0x68U << 1), (0x69U << 1)};
    uint8_t who_am_i = 0U;

    s_i2c = hi2c;
    s_addr = 0U;

    /* 找设备并确认 WHO_AM_I */
    for (uint32_t i = 0U; i < sizeof(addresses) / sizeof(addresses[0]); i++)
    {
        if (HAL_I2C_IsDeviceReady(s_i2c, addresses[i], 2U, 50U) == HAL_OK)
        {
            s_addr = addresses[i];
            if ((mpu_read_reg(MPU6050_REG_WHO_AM_I, &who_am_i) == HAL_OK) &&
                (who_am_i == 0x68U))
            {
                break;
            }
            s_addr = 0U;
        }
    }

    if (s_addr == 0U)
    {
        s_i2c = NULL;
        return HAL_ERROR;
    }

    /* 唤醒并配置：100 Hz 采样，DLPF 44 Hz，±2g，±500 deg/s */
    if (mpu_write_reg(MPU6050_REG_PWR_MGMT_1, 0x00U) != HAL_OK)
    {
        return HAL_ERROR;
    }
    HAL_Delay(50U);

    if ((mpu_write_reg(MPU6050_REG_SMPLRT_DIV, 0x09U) != HAL_OK) ||
        (mpu_write_reg(MPU6050_REG_CONFIG, 0x03U) != HAL_OK) ||
        (mpu_write_reg(MPU6050_REG_GYRO_CONFIG, 0x08U) != HAL_OK) ||
        (mpu_write_reg(MPU6050_REG_ACCEL_CONFIG, 0x00U) != HAL_OK))
    {
        return HAL_ERROR;
    }

    return HAL_OK;
}

HAL_StatusTypeDef MPU6050_Read(MPU6050_Data_t *data)
{
    uint8_t buffer[14];

    if ((s_i2c == NULL) || (data == NULL))
    {
        return HAL_ERROR;
    }

    if (HAL_I2C_Mem_Read(s_i2c, s_addr, MPU6050_REG_ACCEL_XOUT_H,
                         I2C_MEMADD_SIZE_8BIT, buffer, sizeof(buffer), 100U) != HAL_OK)
    {
        return HAL_ERROR;
    }

    int16_t accel_x = (int16_t)(((uint16_t)buffer[0] << 8) | buffer[1]);
    int16_t accel_y = (int16_t)(((uint16_t)buffer[2] << 8) | buffer[3]);
    int16_t accel_z = (int16_t)(((uint16_t)buffer[4] << 8) | buffer[5]);
    int16_t temp    = (int16_t)(((uint16_t)buffer[6] << 8) | buffer[7]);
    int16_t gyro_x  = (int16_t)(((uint16_t)buffer[8] << 8) | buffer[9]);
    int16_t gyro_y  = (int16_t)(((uint16_t)buffer[10] << 8) | buffer[11]);
    int16_t gyro_z  = (int16_t)(((uint16_t)buffer[12] << 8) | buffer[13]);

    data->accel_x = (float)accel_x / MPU6050_ACCEL_SCALE;
    data->accel_y = (float)accel_y / MPU6050_ACCEL_SCALE;
    data->accel_z = (float)accel_z / MPU6050_ACCEL_SCALE;
    data->gyro_x  = (float)gyro_x / MPU6050_GYRO_SCALE;
    data->gyro_y  = (float)gyro_y / MPU6050_GYRO_SCALE;
    data->gyro_z  = (float)gyro_z / MPU6050_GYRO_SCALE;
    data->temperature = ((float)temp / 340.0f) + 36.53f;

    return HAL_OK;
}

void MPU6050_CalcAngles(const MPU6050_Data_t *data, float *pitch, float *roll)
{
    float ax = data->accel_x;
    float ay = data->accel_y;
    float az = data->accel_z;

    *pitch = atan2f(ax, sqrtf(ay * ay + az * az)) * MPU6050_RAD_TO_DEG;
    *roll  = atan2f(ay, az) * MPU6050_RAD_TO_DEG;
}
