#ifndef ATTITUDE_FILTER_H
#define ATTITUDE_FILTER_H

#include "mpu6050.h"

typedef struct
{
    float pitch;  /* deg */
    float roll;   /* deg */
    float yaw;    /* deg, 相对航向，会随陀螺仪零偏漂移 */
} Attitude_t;

void Attitude_Init(Attitude_t *att, const MPU6050_Data_t *data);

/* dt 单位：秒 */
void Attitude_Update(Attitude_t *att, const MPU6050_Data_t *data, float dt);

#endif /* ATTITUDE_FILTER_H */
