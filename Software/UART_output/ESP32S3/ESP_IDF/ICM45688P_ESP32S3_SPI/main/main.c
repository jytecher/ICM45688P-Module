// Jytecher（原JYTech）ICM45688P 串口输出示例
// 官网: www.jytecher.com | QQ技术交流群: 1047015163
#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "IMU.h"

// VCC -------- 3.3V（若模块带 LDO 也可接 5V，注意 IO 电平需为 3.3V）
// SPI 模式接线（ESP32-S3 SPI2_HOST / FSPI 默认引脚，可在 icm45688p_port.c 修改）
// GPIO10 ------------------------ CS
// GPIO11 ------------------------ MOSI (SDI)
// GPIO12 ------------------------ SCLK
// GPIO13 ------------------------ MISO (SDO)

static float accel_mg[3];
static float gyro_dps[3];
static float temperature_degc;

void app_main(void)
{
    if (IMU_Init() != 0) {
        printf("ICM45688P init failed\r\n");
        while (1) {
            vTaskDelay(pdMS_TO_TICKS(1000));
        }
    }

    vTaskDelay(pdMS_TO_TICKS(100));

    printf("\r\n=========================================\r\n");
    printf("  Jytecher (formerly JYTech) ICM45688P Demo (ESP32-S3 SPI)\r\n");
    printf("  Web: www.jytecher.com  QQ: 1047015163\r\n");
    printf("  Output: accel / gyro / temperature\r\n");
    printf("-----------------------------------------\r\n");
    printf("=========================================\r\n");

    while (1) {
        if (IMU_ReadData(accel_mg, gyro_dps, &temperature_degc) == 0) {
            printf("acc(mg):%.2f\t%.2f\t%.2f\tgyro(dps):%.2f\t%.2f\t%.2f\ttemp(C):%.2f\r\n",
                   accel_mg[0], accel_mg[1], accel_mg[2],
                   gyro_dps[0], gyro_dps[1], gyro_dps[2],
                   temperature_degc);
        }
        vTaskDelay(pdMS_TO_TICKS(20));
    }
}
