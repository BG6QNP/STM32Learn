#ifndef TEXT_FORMAT_H
#define TEXT_FORMAT_H

#include <stdint.h>

/* 把放大后的整数格式化为定点字符串，例如 123 -> "12.3" */
char *Text_AppendFixed(char *p, int32_t value, uint8_t decimals, uint8_t sign_always);

/* 把相对航向格式化为三位数字，例如 -45 -> "315" */
char *Text_AppendHeading(char *p, float yaw);

/* 四舍五入到定点整数，例如 12.34, 10 -> 123 */
int32_t Text_RoundScaled(float value, float scale);

#endif /* TEXT_FORMAT_H */
