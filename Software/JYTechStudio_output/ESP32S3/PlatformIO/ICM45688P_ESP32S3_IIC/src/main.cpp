// Jytecher（原JYTech）ICM45688P 上位机二进制帧输出示例
// 官网: www.jytecher.com | QQ技术交流群: 1047015163
#include <Arduino.h>
#include <string.h>
#include "IMU.h"

// VCC -------- 3.3V（若模块带 LDO 也可接 5V，注意 IO 电平需为 3.3V）
// I2C 模式接线（可在 icm45688p_port.cpp 修改）
// GPIO8  ------------------------ SDA
// GPIO9  ------------------------ SCL
// CS / AP_CS 需拉高至 3.3V（模块默认上拉）
// Pin1(AD0/SDO) 注意：ICM45688P(v1.2板) 无板载上下拉，I2C 模式禁止悬空，
// 必须外接 VCC(0x69) 或 GND(0x68)！
// I2C 地址可在 icm45688p_port 中通过 ICM_I2C_ADDR 宏配置（ICM_I2C_ADDR_HIGH / ICM_I2C_ADDR_LOW）

static float accel_mg[3];
static float gyro_dps[3];
static float temperature_degc;

static void Jytecher_SendFrame(void)
{
    uint8_t frame[56] = {0};
    int16_t accel_raw[3];
    int16_t gyro_raw[3];
    int16_t temp_raw = (int16_t)(temperature_degc * 100.0f);
    uint8_t checksum = 0;

    for (uint8_t i = 0; i < 3; i++) {
        float accel_g = accel_mg[i] / 1000.0f;
        accel_raw[i] = (int16_t)(accel_mg[i] * 2.048f);
        gyro_raw[i] = (int16_t)(gyro_dps[i] * 16.4f);
        memcpy(&frame[30 + i * 4], &accel_g, sizeof(accel_g));
        memcpy(&frame[42 + i * 4], &gyro_dps[i], sizeof(gyro_dps[i]));
    }

    frame[0] = 0xAA;
    frame[1] = 0x55;
    frame[2] = 0x02;
    frame[3] = 0x36;
    memcpy(&frame[4], accel_raw, sizeof(accel_raw));
    memcpy(&frame[10], gyro_raw, sizeof(gyro_raw));
    memcpy(&frame[28], &temp_raw, sizeof(temp_raw));

    for (uint8_t i = 2; i <= 53; i++) {
        checksum += frame[i];
    }
    frame[54] = checksum;
    frame[55] = 0x5A;

    Serial.write(frame, sizeof(frame));
}

void setup()
{
    Serial.begin(115200);
    delay(200);

    if (IMU_Init() != 0) {
        while (1) {
            delay(1000);
        }
    }

    delay(100);
}

void loop()
{
    if (IMU_ReadData(accel_mg, gyro_dps, &temperature_degc) == 0) {
        Jytecher_SendFrame();
    }
    delay(20);
}
