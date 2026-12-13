/*
 * 3D 陀螺仪姿态显示
 *
 * 三个不同半径、互相垂直的圆环组成陀螺仪：
 *   - 强透视放大近处圆环
 *   - 背面线段用点线，正面线段用实线
 *   - 正面节点加粗，中心绘制带高光的球体
 *
 * 右侧显示 Pitch / Roll / Yaw。
 */

#include "attitude_view.h"
#include "text_format.h"
#include "ssd1306.h"
#include "ssd1306_fonts.h"
#include <math.h>

#define VIEW_CENTER_X       30
#define VIEW_CENTER_Y       32
#define TEXT_X              62
#define DEG_TO_RAD          0.0174532925f
#define RING_SEGMENTS       36U
#define PERSPECTIVE_STRENGTH 0.22f

static const float kCircleSin[36] =
{
     0.000000f,  0.173648f,  0.342020f,  0.500000f,  0.642788f,  0.766044f,
     0.866025f,  0.939693f,  0.984808f,  1.000000f,  0.984808f,  0.939693f,
     0.866025f,  0.766044f,  0.642788f,  0.500000f,  0.342020f,  0.173648f,
     0.000000f, -0.173648f, -0.342020f, -0.500000f, -0.642788f, -0.766044f,
    -0.866025f, -0.939693f, -0.984808f, -1.000000f, -0.984808f, -0.939693f,
    -0.866025f, -0.766044f, -0.642788f, -0.500000f, -0.342020f, -0.173648f,
};

static const float kCircleCos[36] =
{
     1.000000f,  0.984808f,  0.939693f,  0.866025f,  0.766044f,  0.642788f,
     0.500000f,  0.342020f,  0.173648f,  0.000000f, -0.173648f, -0.342020f,
    -0.500000f, -0.642788f, -0.766044f, -0.866025f, -0.939693f, -0.984808f,
    -1.000000f, -0.984808f, -0.939693f, -0.866025f, -0.766044f, -0.642788f,
    -0.500000f, -0.342020f, -0.173648f,  0.000000f,  0.173648f,  0.342020f,
     0.500000f,  0.642788f,  0.766044f,  0.866025f,  0.939693f,  0.984808f,
};

static void project_point(float x, float y, float z,
                          float yaw_cos, float yaw_sin,
                          float pitch_cos, float pitch_sin,
                          float roll_cos, float roll_sin,
                          float scale,
                          int16_t *screen_x, int16_t *screen_y, float *depth)
{
    /* yaw 绕 Z 轴 */
    float x1 = (x * yaw_cos) - (y * yaw_sin);
    float y1 = (x * yaw_sin) + (y * yaw_cos);
    float z1 = z;

    /* pitch 绕 Y 轴 */
    float x2 = (x1 * pitch_cos) + (z1 * pitch_sin);
    float z2 = (-x1 * pitch_sin) + (z1 * pitch_cos);

    /* roll 绕 X 轴 */
    float y3 = (y1 * roll_cos) - (z2 * roll_sin);
    float z3 = (y1 * roll_sin) + (z2 * roll_cos);

    float perspective = 1.0f / (1.0f - (PERSPECTIVE_STRENGTH * y3));

    *screen_x = (int16_t)(VIEW_CENTER_X + (x2 * scale * perspective));
    *screen_y = (int16_t)(VIEW_CENTER_Y - (z3 * scale * perspective));
    *depth = y3;
}

static void draw_dotted_line(int16_t x1, int16_t y1, int16_t x2, int16_t y2)
{
    int16_t dx = (x2 > x1) ? (x2 - x1) : (x1 - x2);
    int16_t sx = (x1 < x2) ? 1 : -1;
    int16_t dy = (y2 > y1) ? (y1 - y2) : (y2 - y1);
    int16_t sy = (y1 < y2) ? 1 : -1;
    int16_t err = dx + dy;
    uint8_t draw = 1U;

    while (1)
    {
        if (draw != 0U)
        {
            ssd1306_DrawPixel((uint8_t)x1, (uint8_t)y1, White);
        }
        draw ^= 1U;

        if ((x1 == x2) && (y1 == y2))
        {
            break;
        }

        int16_t e2 = (int16_t)(err * 2);
        if (e2 >= dy)
        {
            err += dy;
            x1 += sx;
        }
        if (e2 <= dx)
        {
            err += dx;
            y1 += sy;
        }
    }
}

/*
 * visible_pass = 0：只画背面点线
 * visible_pass = 1：只画正面实线，并在正面节点加粗
 */
static void draw_ring(uint8_t ring, float radius, uint8_t visible_pass,
                      float yaw_cos, float yaw_sin,
                      float pitch_cos, float pitch_sin,
                      float roll_cos, float roll_sin)
{
    int16_t prev_x = 0;
    int16_t prev_y = 0;
    float prev_depth = 0.0f;

    for (uint8_t i = 0U; i <= RING_SEGMENTS; i++)
    {
        uint8_t index = (i < RING_SEGMENTS) ? i : 0U;
        float s = kCircleSin[index];
        float c = kCircleCos[index];
        float x;
        float y;
        float z;

        if (ring == 0U)
        {
            x = c;
            y = s;
            z = 0.0f;
        }
        else if (ring == 1U)
        {
            x = 0.0f;
            y = c;
            z = s;
        }
        else
        {
            x = c;
            y = 0.0f;
            z = s;
        }

        int16_t screen_x;
        int16_t screen_y;
        float depth;

        project_point(x, y, z,
                      yaw_cos, yaw_sin,
                      pitch_cos, pitch_sin,
                      roll_cos, roll_sin,
                      radius,
                      &screen_x, &screen_y, &depth);

        if (i > 0U)
        {
            uint8_t hidden = ((prev_depth < 0.0f) && (depth < 0.0f)) ? 1U : 0U;

            if (((visible_pass != 0U) && (hidden == 0U)) ||
                ((visible_pass == 0U) && (hidden != 0U)))
            {
                if (hidden != 0U)
                {
                    draw_dotted_line(prev_x, prev_y, screen_x, screen_y);
                }
                else
                {
                    ssd1306_Line((uint8_t)prev_x, (uint8_t)prev_y,
                                 (uint8_t)screen_x, (uint8_t)screen_y, White);
                }
            }
        }

        /* 正面节点加粗，增加近大远小的立体感 */
        if ((visible_pass != 0U) && ((i % 6U) == 0U) && (depth > 0.45f))
        {
            ssd1306_FillRectangle((uint8_t)(screen_x - 1U),
                                  (uint8_t)(screen_y - 1U),
                                  (uint8_t)(screen_x + 1U),
                                  (uint8_t)(screen_y + 1U), White);
        }

        prev_x = screen_x;
        prev_y = screen_y;
        prev_depth = depth;
    }
}

static void draw_core(void)
{
    /* 外圈 + 实心球 + 偏移高光，模拟一个有体积的中心球 */
    ssd1306_DrawCircle(VIEW_CENTER_X, VIEW_CENTER_Y, 5U, White);
    ssd1306_FillCircle(VIEW_CENTER_X, VIEW_CENTER_Y, 3U, White);
    ssd1306_FillCircle(VIEW_CENTER_X + 1U, VIEW_CENTER_Y + 1U, 1U, Black);
}

static void draw_gyroscope(const Attitude_t *att)
{
    float yaw = att->yaw * DEG_TO_RAD;
    float pitch = att->pitch * DEG_TO_RAD;
    float roll = att->roll * DEG_TO_RAD;

    float yaw_cos = cosf(yaw);
    float yaw_sin = sinf(yaw);
    float pitch_cos = cosf(pitch);
    float pitch_sin = sinf(pitch);
    float roll_cos = cosf(roll);
    float roll_sin = sinf(roll);

    /* 背面层 */
    draw_ring(0U, 19.0f, 0U, yaw_cos, yaw_sin, pitch_cos, pitch_sin, roll_cos, roll_sin);
    draw_ring(1U, 15.5f, 0U, yaw_cos, yaw_sin, pitch_cos, pitch_sin, roll_cos, roll_sin);
    draw_ring(2U, 12.0f, 0U, yaw_cos, yaw_sin, pitch_cos, pitch_sin, roll_cos, roll_sin);

    /* 中心球体夹在前后层中间，形成遮挡关系 */
    draw_core();

    /* 正面层 */
    draw_ring(0U, 19.0f, 1U, yaw_cos, yaw_sin, pitch_cos, pitch_sin, roll_cos, roll_sin);
    draw_ring(1U, 15.5f, 1U, yaw_cos, yaw_sin, pitch_cos, pitch_sin, roll_cos, roll_sin);
    draw_ring(2U, 12.0f, 1U, yaw_cos, yaw_sin, pitch_cos, pitch_sin, roll_cos, roll_sin);
}

void AttitudeView_ShowError(void)
{
    ssd1306_Fill(Black);

    ssd1306_SetCursor(0, 0);
    ssd1306_WriteString("MPU6050", Font_7x10, White);

    ssd1306_SetCursor(0, 14);
    ssd1306_WriteString("NOT FOUND", Font_7x10, White);

    ssd1306_SetCursor(0, 30);
    ssd1306_WriteString("Check wiring", Font_6x8, White);

    ssd1306_SetCursor(0, 40);
    ssd1306_WriteString("I2C1: PB6/PB7", Font_6x8, White);

    ssd1306_SetCursor(0, 50);
    ssd1306_WriteString("or I2C2 PB10/11", Font_6x8, White);

    ssd1306_UpdateScreen();
}

void AttitudeView_Draw(const Attitude_t *att)
{
    char value[12];
    char *p;

    if (att == NULL)
    {
        return;
    }

    ssd1306_Fill(Black);

    draw_gyroscope(att);

    /* Pitch */
    ssd1306_SetCursor(TEXT_X, 0);
    ssd1306_WriteString("PITCH", Font_6x8, White);

    p = value;
    p = Text_AppendFixed(p, Text_RoundScaled(att->pitch, 10.0f), 1U, 1U);
    *p = '\0';
    ssd1306_SetCursor(TEXT_X, 8);
    ssd1306_WriteString(value, Font_7x10, White);

    /* Roll */
    ssd1306_SetCursor(TEXT_X, 20);
    ssd1306_WriteString("ROLL", Font_6x8, White);

    p = value;
    p = Text_AppendFixed(p, Text_RoundScaled(att->roll, 10.0f), 1U, 1U);
    *p = '\0';
    ssd1306_SetCursor(TEXT_X, 28);
    ssd1306_WriteString(value, Font_7x10, White);

    /* Yaw */
    ssd1306_SetCursor(TEXT_X, 40);
    ssd1306_WriteString("YAW", Font_6x8, White);

    (void)Text_AppendHeading(value, att->yaw);
    ssd1306_SetCursor(TEXT_X, 48);
    ssd1306_WriteString(value, Font_7x10, White);

    ssd1306_UpdateScreen();
}
