// Jytecher（原JYTech）ICM45688P 串口输出示例
// 官网: www.jytecher.com | QQ技术交流群: 1047015163
#include <Arduino.h>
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

void setup()
{
    Serial.begin(115200);
    delay(200);

    if (IMU_Init() != 0) {
        Serial.println("ICM45688P init failed");
        while (1) {
            delay(1000);
        }
    }

    delay(100);

    Serial.print("\r\n=========================================\r\n");
    Serial.print("  Jytecher (formerly JYTech) ICM45688P Demo (ESP32-S3 I2C)\r\n");
    Serial.print("  Web: www.jytecher.com  QQ: 1047015163\r\n");
    Serial.print("  Output: accel / gyro / temperature\r\n");
    Serial.print("-----------------------------------------\r\n");
    Serial.print("=========================================\r\n");
}

void loop()
{
    if (IMU_ReadData(accel_mg, gyro_dps, &temperature_degc) == 0) {
        Serial.printf("acc(mg):%.2f\t%.2f\t%.2f\tgyro(dps):%.2f\t%.2f\t%.2f\ttemp(C):%.2f\r\n",
                      accel_mg[0], accel_mg[1], accel_mg[2],
                      gyro_dps[0], gyro_dps[1], gyro_dps[2],
                      temperature_degc);
    }
    delay(20);
}
