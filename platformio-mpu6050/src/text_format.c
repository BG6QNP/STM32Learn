/*
 * 轻量文本格式化
 *
 * 不依赖 printf/snprintf，避免把 newlib 格式化库链接进固件。
 */

#include "text_format.h"

static char *append_uint(char *p, uint32_t value)
{
    char tmp[10];
    uint8_t n = 0U;

    do
    {
        tmp[n++] = (char)('0' + (value % 10U));
        value /= 10U;
    } while ((value != 0U) && (n < sizeof(tmp)));

    while (n > 0U)
    {
        *p++ = tmp[--n];
    }
    return p;
}

char *Text_AppendFixed(char *p, int32_t value, uint8_t decimals, uint8_t sign_always)
{
    uint32_t abs_value;
    uint32_t divisor = (decimals == 2U) ? 100U : 10U;

    if (value < 0)
    {
        *p++ = '-';
        abs_value = (uint32_t)(-value);
    }
    else
    {
        if (sign_always != 0U)
        {
            *p++ = '+';
        }
        abs_value = (uint32_t)value;
    }

    p = append_uint(p, abs_value / divisor);
    *p++ = '.';

    uint32_t fraction = abs_value % divisor;
    if ((decimals == 2U) && (fraction < 10U))
    {
        *p++ = '0';
    }
    return append_uint(p, fraction);
}

char *Text_AppendHeading(char *p, float yaw)
{
    int32_t heading = (int32_t)((yaw >= 0.0f) ? (yaw + 0.5f) : (yaw - 0.5f));

    heading %= 360;
    if (heading < 0)
    {
        heading += 360;
    }

    *p++ = (char)('0' + (heading / 100));
    *p++ = (char)('0' + ((heading / 10) % 10));
    *p++ = (char)('0' + (heading % 10));
    *p = '\0';
    return p;
}

int32_t Text_RoundScaled(float value, float scale)
{
    float scaled = value * scale;
    return (int32_t)((scaled >= 0.0f) ? (scaled + 0.5f) : (scaled - 0.5f));
}
