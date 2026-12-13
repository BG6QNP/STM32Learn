/*
 * FreeRTOS 应用任务
 *
 * sensor_task  : 100 Hz 读取 MPU6050 并做互补滤波
 * display_task : 约 30 FPS 刷新 OLED
 * led_task     : PC13 心跳
 *
 * 传感器任务通过长度为 1 的队列发布最新姿态，显示任务只读取最新值。
 */

#include "app_tasks.h"
#include "board.h"
#include "mpu6050.h"
#include "attitude_view.h"

extern void xPortSysTickHandler(void);

#define SENSOR_TASK_STACK   192U
#define DISPLAY_TASK_STACK  192U
#define LED_TASK_STACK      96U

#define SENSOR_PRIORITY     3U
#define DISPLAY_PRIORITY    2U
#define LED_PRIORITY        1U

#define SENSOR_PERIOD_MS    10U
#define DISPLAY_PERIOD_MS   33U
#define LED_PERIOD_MS       500U

static QueueHandle_t s_attitude_queue;
static volatile uint8_t s_rtos_running;

static void SensorTask(void *argument);
static void DisplayTask(void *argument);
static void LedTask(void *argument);

BaseType_t AppTasks_Init(void)
{
    s_attitude_queue = xQueueCreate(1U, sizeof(AppAttitudeMessage_t));
    if (s_attitude_queue == NULL)
    {
        return pdFAIL;
    }

    if (xTaskCreate(SensorTask, "sensor", SENSOR_TASK_STACK, NULL,
                    SENSOR_PRIORITY, NULL) != pdPASS)
    {
        return pdFAIL;
    }

    if (xTaskCreate(DisplayTask, "display", DISPLAY_TASK_STACK, NULL,
                    DISPLAY_PRIORITY, NULL) != pdPASS)
    {
        return pdFAIL;
    }

    if (xTaskCreate(LedTask, "led", LED_TASK_STACK, NULL,
                    LED_PRIORITY, NULL) != pdPASS)
    {
        return pdFAIL;
    }

    return pdPASS;
}

void AppTasks_Start(void)
{
    s_rtos_running = 1U;
    vTaskStartScheduler();
    s_rtos_running = 0U;
}

/* 由 src/systick.S 调用，必须保留符号 */
__attribute__((used)) void App_RtosTick(void)
{
    if (s_rtos_running != 0U)
    {
        xPortSysTickHandler();
    }
}

static void SensorTask(void *argument)
{
    (void)argument;

    Attitude_t attitude = {0};
    uint8_t attitude_ready = 0U;
    TickType_t last_wake = xTaskGetTickCount();
    TickType_t last_sample = last_wake;

    while (1)
    {
        MPU6050_Data_t data;
        TickType_t now = xTaskGetTickCount();
        uint8_t sensor_ok = 0U;

        if (MPU6050_Read(&data) == HAL_OK)
        {
            if (attitude_ready == 0U)
            {
                Attitude_Init(&attitude, &data);
                attitude_ready = 1U;
                last_sample = now;
            }
            else
            {
                float dt = (float)(now - last_sample) *
                           (float)portTICK_PERIOD_MS / 1000.0f;
                last_sample = now;
                Attitude_Update(&attitude, &data, dt);
            }
            sensor_ok = 1U;
        }

        AppAttitudeMessage_t message;
        message.attitude = attitude;
        message.sensor_ok = sensor_ok;
        (void)xQueueOverwrite(s_attitude_queue, &message);

        vTaskDelayUntil(&last_wake, pdMS_TO_TICKS(SENSOR_PERIOD_MS));
    }
}

static void DisplayTask(void *argument)
{
    (void)argument;

    TickType_t last_wake = xTaskGetTickCount();
    int8_t last_sensor_ok = -1;

    while (1)
    {
        AppAttitudeMessage_t message;
        if (xQueuePeek(s_attitude_queue, &message, 0U) == pdTRUE)
        {
            if (message.sensor_ok != 0U)
            {
                AttitudeView_Draw(&message.attitude);
                last_sensor_ok = 1;
            }
            else if (last_sensor_ok != 0)
            {
                AttitudeView_ShowError();
                last_sensor_ok = 0;
            }
        }

        vTaskDelayUntil(&last_wake, pdMS_TO_TICKS(DISPLAY_PERIOD_MS));
    }
}

static void LedTask(void *argument)
{
    (void)argument;

    while (1)
    {
        Board_LedToggle();
        vTaskDelay(pdMS_TO_TICKS(LED_PERIOD_MS));
    }
}

void vApplicationStackOverflowHook(TaskHandle_t xTask, char *pcTaskName)
{
    (void)xTask;
    (void)pcTaskName;
    taskDISABLE_INTERRUPTS();
    for (;;)
    {
    }
}

void vApplicationMallocFailedHook(void)
{
    taskDISABLE_INTERRUPTS();
    for (;;)
    {
    }
}
