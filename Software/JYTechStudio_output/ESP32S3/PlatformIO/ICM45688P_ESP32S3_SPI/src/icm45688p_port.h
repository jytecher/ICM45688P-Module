#ifndef ICM45688P_PORT_H
#define ICM45688P_PORT_H

#ifdef __cplusplus
extern "C" {
#endif

/*
 * ICM45688P 驱动与 ESP32-S3 (PlatformIO / Arduino) SPI 底层适配层。
 * 默认接线（ESP32-S3 FSPI / SPI2）：
 *   CS   -> GPIO10
 *   MOSI -> GPIO11
 *   SCLK -> GPIO12
 *   MISO -> GPIO13
 */

int setup_imu(int use_ln, int accel_en, int gyro_en);
int bsp_IcmGetRawData(float accel_mg[3], float gyro_dps[3], float *temp_degc);

#ifdef __cplusplus
}
#endif

#endif
