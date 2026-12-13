/*
 * 互补滤波姿态估计
 *
 * 加速度计提供长期稳定的 Pitch/Roll 参考；
 * 陀螺仪提供短时间快速响应。
 * yaw 只能由陀螺仪 Z 轴积分得到，没有磁力计，因此会缓慢漂移。
 */

#include "attitude_filter.h"

#define ATTITUDE_ALPHA  0.98f
#define ATTITUDE_MAX_DT 0.10f

void Attitude_Init(Attitude_t *att, const MPU6050_Data_t *data)
{
    if ((att == NULL) || (data == NULL))
    {
        return;
    }

    MPU6050_CalcAngles(data, &att->pitch, &att->roll);
    att->yaw = 0.0f;
}

void Attitude_Update(Attitude_t *att, const MPU6050_Data_t *data, float dt)
{
    if ((att == NULL) || (data == NULL) || (dt <= 0.0f))
    {
        return;
    }

    if (dt > ATTITUDE_MAX_DT)
    {
        dt = ATTITUDE_MAX_DT;
    }

    float acc_pitch;
    float acc_roll;
    MPU6050_CalcAngles(data, &acc_pitch, &acc_roll);

    /* 陀螺仪积分 + 加速度计慢速修正 */
    att->pitch = (ATTITUDE_ALPHA * (att->pitch + data->gyro_y * dt)) +
                 ((1.0f - ATTITUDE_ALPHA) * acc_pitch);
    att->roll  = (ATTITUDE_ALPHA * (att->roll + data->gyro_x * dt)) +
                 ((1.0f - ATTITUDE_ALPHA) * acc_roll);

    /* 没有磁力计，yaw 是相对值，会因零偏漂移 */
    att->yaw += data->gyro_z * dt;

    while (att->yaw >= 180.0f)
    {
        att->yaw -= 360.0f;
    }
    while (att->yaw < -180.0f)
    {
        att->yaw += 360.0f;
    }
}
