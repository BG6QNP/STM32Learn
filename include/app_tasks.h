#ifndef APP_TASKS_H
#define APP_TASKS_H

#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "attitude_filter.h"

typedef struct
{
    Attitude_t attitude;
    uint8_t sensor_ok;
} AppAttitudeMessage_t;

/* 初始化队列和任务，成功返回 pdPASS */
BaseType_t AppTasks_Init(void);

/* 设置 RTOS 运行标志并启动调度器 */
void AppTasks_Start(void);

/* SysTick 中断中调用；调度器启动前只维护 HAL tick */
void App_RtosTick(void);

#endif /* APP_TASKS_H */
