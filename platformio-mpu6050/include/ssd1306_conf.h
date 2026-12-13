#ifndef __SSD1306_CONF_H__
#define __SSD1306_CONF_H__

#include <stdint.h>

/* MCU 系列（PlatformIO 编译时可能已经定义过） */
#ifndef STM32F1
#define STM32F1
#endif

/* 使用 I2C 接口 */
#define SSD1306_USE_I2C

/*
 * I2C 句柄由 main.c 提供。
 * 地址放在变量里，启动时会自动探测 0x3C / 0x3D。
 */
extern uint16_t ssd1306_i2c_addr;
#define SSD1306_I2C_PORT   hi2c2
#define SSD1306_I2C_ADDR   ssd1306_i2c_addr

/* 常见 0.96 寸模块：128x64；0.91 寸请改成 32 */
#define SSD1306_WIDTH      128
#define SSD1306_HEIGHT     64

/* 只编译用到的字体，节省 Flash */
#define SSD1306_INCLUDE_FONT_6x8
#define SSD1306_INCLUDE_FONT_7x10

#endif /* __SSD1306_CONF_H__ */
