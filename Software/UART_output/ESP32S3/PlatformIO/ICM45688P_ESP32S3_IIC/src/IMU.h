#ifndef ICM45688P_DEMO_IMU_H
#define ICM45688P_DEMO_IMU_H

#ifdef __cplusplus
extern "C" {
#endif

int IMU_Init(void);
int IMU_ReadData(float accel_mg[3], float gyro_dps[3], float *temperature_degc);

#ifdef __cplusplus
}
#endif

#endif
