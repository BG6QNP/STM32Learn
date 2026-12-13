/*
 * SysTick 中断入口。
 *
 * 单独放在汇编文件里，不参与 LTO。
 * 启动文件的向量表通过汇编符号引用中断入口，LTO 无法看到这个引用；
 * 如果 SysTick_Handler 写在 C 文件里，可能被 LTO 丢掉，
 * 导致 SysTick 中断跳到 Default_Handler 死循环。
 *
 * HAL_Delay()/HAL_GetTick() 依赖 HAL_IncTick()；
 * FreeRTOS 运行后还需要调用 xPortSysTickHandler()。
 * 调度器启动前由 App_RtosTick() 自动跳过 RTOS tick。
 */

    .syntax unified
    .cpu cortex-m3
    .thumb

    .section .text.SysTick_Handler, "ax", %progbits
    .global SysTick_Handler
    .type SysTick_Handler, %function
    .thumb_func
SysTick_Handler:
    push {lr}
    bl HAL_IncTick
    bl App_RtosTick
    pop {pc}
    .size SysTick_Handler, . - SysTick_Handler
