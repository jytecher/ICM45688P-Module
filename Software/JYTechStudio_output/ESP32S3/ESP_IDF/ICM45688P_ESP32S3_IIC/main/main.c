// Jytecher（原JYTech）ICM45688P 上位机二进制帧输出示例
// 官网: www.jytecher.com | QQ技术交流群: 1047015163
#include <stdint.h>
#include <string.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/uart.h"
#include "IMU.h"

// VCC -------- 3.3V（若模块带 LDO 也可接 5V，注意 IO 电平需为 3.3V）
// I2C 模式接线（可在 icm45688p_port.c 修改）
// GPIO8  ------------------------ SDA
// GPIO9  ------------------------ SCL
// CS / AP_CS 需拉高至 3.3V（模块默认上拉）
// Pin1(AD0/SDO) 注意：ICM45688P(v1.2板) 无板载上下拉，I2C 模式禁止悬空，
// 必须外接 VCC(0x69) 或 GND(0x68)！
// I2C 地址可在 icm45688p_port 中通过 ICM_I2C_ADDR 宏配置（ICM_I2C_ADDR_HIGH / ICM_I2C_ADDR_LOW）

/* 使用 UART0 直接发送原始二进制帧，绕过 stdout 的 CRLF 转换 */
#define JYTECHER_UART_PORT  UART_NUM_0
#define JYTECHER_UART_BAUD  115200

static float accel_mg[3];
static float gyro_dps[3];
static float temperature_degc;

static void jytecher_uart_init(void)
{
    uart_config_t uart_cfg;
    memset(&uart_cfg, 0, sizeof(uart_cfg));
    uart_cfg.baud_rate = JYTECHER_UART_BAUD;
    uart_cfg.data_bits = UART_DATA_8_BITS;
    uart_cfg.parity    = UART_PARITY_DISABLE;
    uart_cfg.stop_bits = UART_STOP_BITS_1;
    uart_cfg.flow_ctrl = UART_HW_FLOWCTRL_DISABLE;
#ifdef UART_SCLK_DEFAULT
    uart_cfg.source_clk = UART_SCLK_DEFAULT;
#else
    uart_cfg.source_clk = UART_SCLK_APB;
#endif

    uart_driver_install(JYTECHER_UART_PORT, 256, 0, 0, NULL, 0);
    uart_param_config(JYTECHER_UART_PORT, &uart_cfg);
}

static void Jytecher_SendFrame(void)
{
    uint8_t frame[56] = {0};
    int16_t accel_raw[3];
    int16_t gyro_raw[3];
    int16_t temp_raw = (int16_t)(temperature_degc * 100.0f);
    uint8_t checksum = 0;
    uint8_t i;

    for (i = 0; i < 3; i++) {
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

    for (i = 2; i <= 53; i++) {
        checksum += frame[i];
    }
    frame[54] = checksum;
    frame[55] = 0x5A;

    uart_write_bytes(JYTECHER_UART_PORT, (const char *)frame, sizeof(frame));
}

void app_main(void)
{
    jytecher_uart_init();

    if (IMU_Init() != 0) {
        while (1) {
            vTaskDelay(pdMS_TO_TICKS(1000));
        }
    }

    vTaskDelay(pdMS_TO_TICKS(100));

    while (1) {
        if (IMU_ReadData(accel_mg, gyro_dps, &temperature_degc) == 0) {
            Jytecher_SendFrame();
        }
        vTaskDelay(pdMS_TO_TICKS(20));
    }
}
