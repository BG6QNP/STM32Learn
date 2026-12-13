/*
 * STM32F103C8T6 + MPU6050 3D 陀螺仪姿态显示
 *
 * 应用层：
 *   - 初始化 MPU6050
 *   - 100 Hz 调度采样
 *   - 互补滤波
 *   - 约 30 FPS 刷新 3D 姿态陀螺仪
 *
 * 硬件接线：
 *   OLED:    SCL=PB10, SDA=PB11, VCC=3.3V, GND=GND
 *   MPU6050: SCL=PB6,  SDA=PB7,  VCC=3.3V, GND=GND, AD0=GND
 *   也兼容 MPU6050 与 OLED 共用 I2C2。
 */

#include "board.h"
#include "mpu6050.h"
#include "attitude_filter.h"
#include "attitude_view.h"

#define SAMPLE_PERIOD_MS   10U
#define DISPLAY_PERIOD_MS  33U
#define LED_PERIOD_MS      500U

int main(void)
{
    Board_Init();

    /* 优先 I2C1；共享 I2C2 时自动切换 */
    HAL_StatusTypeDef sensor_status = MPU6050_Init(&hi2c1);
    if (sensor_status != HAL_OK)
    {
        sensor_status = MPU6050_Init(&hi2c2);
    }

    uint32_t last_led = HAL_GetTick();

    if (sensor_status != HAL_OK)
    {
        AttitudeView_ShowError();

        while (1)
        {
            uint32_t now = HAL_GetTick();
            if ((now - last_led) >= LED_PERIOD_MS)
            {
                last_led = now;
                Board_LedToggle();
            }
            HAL_Delay(10U);
        }
    }

    Attitude_t attitude;
    MPU6050_Data_t data;
    uint8_t attitude_ready = 0U;
    uint8_t error_shown = 0U;

    uint32_t last_read = HAL_GetTick();
    uint32_t last_display = last_read;
    uint32_t last_time = last_read;

    while (1)
    {
        uint32_t now = HAL_GetTick();

        if ((now - last_read) >= SAMPLE_PERIOD_MS)
        {
            last_read = now;

            if (MPU6050_Read(&data) == HAL_OK)
            {
                if (attitude_ready == 0U)
                {
                    Attitude_Init(&attitude, &data);
                    attitude_ready = 1U;
                    last_time = now;
                }
                else
                {
                    float dt = (float)(now - last_time) / 1000.0f;
                    last_time = now;
                    Attitude_Update(&attitude, &data, dt);
                }

                error_shown = 0U;

                if ((now - last_display) >= DISPLAY_PERIOD_MS)
                {
                    AttitudeView_Draw(&attitude);
                    last_display = now;
                }
            }
            else if (error_shown == 0U)
            {
                AttitudeView_ShowError();
                error_shown = 1U;
            }
        }

        if ((now - last_led) >= LED_PERIOD_MS)
        {
            last_led = now;
            Board_LedToggle();
        }
    }
}
