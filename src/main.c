/*
 * STM32F103C8T6 + MPU6050 + FreeRTOS
 *
 * 应用层：
 *   - 初始化 MPU6050 和 FreeRTOS 任务
 *   - sensor_task  : 100 Hz 采样 + 互补滤波
 *   - display_task : 约 30 FPS 刷新 3D 姿态陀螺仪
 *   - led_task     : PC13 心跳
 */

#include "board.h"
#include "mpu6050.h"
#include "attitude_view.h"
#include "app_tasks.h"

static void Error_Blink(void) __attribute__((noreturn));

int main(void)
{
    Board_Init();

    /* 优先 I2C1；共享 I2C2 时自动切换 */
    HAL_StatusTypeDef sensor_status = MPU6050_Init(&hi2c1);
    if (sensor_status != HAL_OK)
    {
        sensor_status = MPU6050_Init(&hi2c2);
    }

    if (sensor_status != HAL_OK)
    {
        AttitudeView_ShowError();
        Error_Blink();
    }

    if (AppTasks_Init() != pdPASS)
    {
        Error_Blink();
    }

    AppTasks_Start();

    /* 调度器正常运行不会返回这里 */
    Error_Blink();
}

static void Error_Blink(void)
{
    while (1)
    {
        Board_LedToggle();
        HAL_Delay(100U);
    }
}
