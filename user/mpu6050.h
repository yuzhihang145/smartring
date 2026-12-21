#ifndef __MPU6050_H
#define __MPU6050_H

#include <stdint.h>

/* MPU6050 六轴 IMU 驱动（软件 I2C，PB6=SCL, PB7=SDA）
 * 用于计步：读取三轴加速度，检测步行引起的周期性加速度变化。
 */
void    MPU6050_Init(void);
uint8_t MPU6050_Probe(void);                 /* 返回 1=检测到 MPU6050 */
void    MPU6050_ReadAccel(int16_t *ax, int16_t *ay, int16_t *az);

/* 计步：每 20ms 调用一次 Step_Update()，内部做峰值检测 */
void    Step_Init(void);
void    Step_Update(void);
uint32_t Step_GetCount(void);
void    Step_Reset(void);

#endif /* __MPU6050_H */
