#include <Arduino.h>
#include <Wire.h>
#include <stdio.h>
#include <string.h>

#include "inv_imu_driver.h"
#include "icm45688p_port.h"

/* ESP32-S3 默认 I2C 引脚与地址，可按实际硬件修改 */
#define ICM_I2C_SDA_PIN   8
#define ICM_I2C_SCL_PIN   9
/*
 * I2C 7位从机地址宏配置（由模块 Pin1/AD0 引脚电平决定）：
 *   - ICM_I2C_ADDR_LOW  (0x68): Pin1(AD0) 接 GND
 *   - ICM_I2C_ADDR_HIGH (0x69): Pin1(AD0) 接 VCC(3.3V)
 * 模块硬件注意：
 *   - ICM45688P 模块采用 v1.2 硬件板，Pin1(AD0) 无板载上下拉电阻！
 *   - I2C 模式下 Pin1(AD0) 禁止悬空，必须手动外接 VCC(3.3V) 选 0x69 或外接 GND 选 0x68！
 * 修改下方 ICM_I2C_ADDR 宏即可切换（也可通过编译宏 -DICM_I2C_ADDR=0x68 覆盖）。
 */
#define ICM_I2C_ADDR_LOW   0x68U
#define ICM_I2C_ADDR_HIGH  0x69U
#ifndef ICM_I2C_ADDR
#define ICM_I2C_ADDR       ICM_I2C_ADDR_HIGH
#endif
#define ICM_I2C_CLOCK_HZ  400000U

#define ICM_ENABLE_DEBUG_LOG 1

#if ICM_ENABLE_DEBUG_LOG
#define INV_MSG(msg, ...) Serial.printf("%d," msg "\r\n", __LINE__, ##__VA_ARGS__)
#else
#define INV_MSG(msg, ...) ((void)0)
#endif

static inv_imu_device_t imu_dev;

static void esp_sleep_us(uint32_t us)
{
    if (us >= 1000U) {
        delay(us / 1000U);
        us %= 1000U;
    }
    if (us > 0U) {
        delayMicroseconds(us);
    }
}

static int si_print_error_if_any(int rc)
{
#if ICM_ENABLE_DEBUG_LOG
    if (rc != 0) {
        switch (rc) {
        case INV_IMU_ERROR:
            Serial.printf("Unspecified error (%d)\r\n", rc);
            break;
        case INV_IMU_ERROR_TRANSPORT:
            Serial.printf("Error occurred at transport level (%d)\r\n", rc);
            break;
        case INV_IMU_ERROR_TIMEOUT:
            Serial.printf("Action did not complete in the expected time window (%d)\r\n", rc);
            break;
        case INV_IMU_ERROR_BAD_ARG:
            Serial.printf("Invalid argument provided (%d)\r\n", rc);
            break;
        case INV_IMU_ERROR_EDMP_BUF_EMPTY:
            Serial.printf("EDMP buffer is empty (%d)\r\n", rc);
            break;
        default:
            Serial.printf("Unknown error (%d)\r\n", rc);
            break;
        }
    }
#endif
    return rc;
}

#define SI_CHECK_RC(rc)                                                   \
    do {                                                                  \
        if (si_print_error_if_any(rc)) {                                  \
            INV_MSG("At %s (line %d)", __FILE__, __LINE__);               \
            delay(100);                                                   \
            return rc;                                                    \
        }                                                                 \
    } while (0)

static int icm45688p_read_regs(uint8_t reg, uint8_t *buf, uint32_t len)
{
    if (buf == NULL || len == 0U) {
        return -1;
    }

    Wire.beginTransmission((uint8_t)ICM_I2C_ADDR);
    Wire.write(reg);
    if (Wire.endTransmission(false) != 0) {
        return -1;
    }

    size_t received = Wire.requestFrom((uint8_t)ICM_I2C_ADDR, (size_t)len, true);
    if (received != (size_t)len) {
        return -1;
    }

    for (uint32_t i = 0; i < len; i++) {
        buf[i] = (uint8_t)Wire.read();
    }

    return 0;
}

static int icm45688p_write_regs(uint8_t reg, const uint8_t *buf, uint32_t len)
{
    if (buf == NULL || len == 0U) {
        return -1;
    }

    Wire.beginTransmission((uint8_t)ICM_I2C_ADDR);
    Wire.write(reg);
    if (Wire.write(buf, (size_t)len) != (size_t)len) {
        Wire.endTransmission(true);
        return -1;
    }

    return (Wire.endTransmission(true) == 0) ? 0 : -1;
}

extern "C" int setup_imu(int use_ln, int accel_en, int gyro_en)
{
    int                      rc     = 0;
    uint8_t                  whoami = 0;
    inv_imu_int_pin_config_t int_pin_config;
    inv_imu_int_state_t      int_config;

    Wire.begin(ICM_I2C_SDA_PIN, ICM_I2C_SCL_PIN, ICM_I2C_CLOCK_HZ);

    memset(&imu_dev, 0, sizeof(imu_dev));
    imu_dev.transport.read_reg   = icm45688p_read_regs;
    imu_dev.transport.write_reg  = icm45688p_write_regs;
    imu_dev.transport.serif_type = UI_I2C;
    imu_dev.transport.sleep_us   = esp_sleep_us;

    /* 等待传感器上电稳定 */
    delay(100);

    /* 读取并校验 WHO_AM_I (期望值 0xE7；I2C 首次 NACK 驱动内部自动重试一次) */
    rc |= inv_imu_get_who_am_i(&imu_dev, &whoami);
    SI_CHECK_RC(rc);
    if (whoami != INV_IMU_WHOAMI) {
        INV_MSG("Erroneous WHOAMI value.");
        INV_MSG("  - Read 0x%02x", whoami);
        INV_MSG("  - Expected 0x%02x", INV_IMU_WHOAMI);
        return -1;
    }

    /* 软复位 */
    rc |= inv_imu_soft_reset(&imu_dev);
    SI_CHECK_RC(rc);

    /* 配置 INT1 中断引脚：高有效、脉冲、推挽 */
    int_pin_config.int_polarity = INTX_CONFIG2_INTX_POLARITY_HIGH;
    int_pin_config.int_mode     = INTX_CONFIG2_INTX_MODE_PULSE;
    int_pin_config.int_drive    = INTX_CONFIG2_INTX_DRIVE_PP;
    rc |= inv_imu_set_pin_config_int(&imu_dev, INV_IMU_INT1, &int_pin_config);
    SI_CHECK_RC(rc);

    /* 使能 DRDY 中断映射 */
    memset(&int_config, INV_IMU_DISABLE, sizeof(int_config));
    int_config.INV_UI_DRDY = INV_IMU_ENABLE;
    rc |= inv_imu_set_config_int(&imu_dev, INV_IMU_INT1, &int_config);
    SI_CHECK_RC(rc);

    /* 量程：加速度 ±4g，陀螺仪 ±1000 dps */
    rc |= inv_imu_set_accel_fsr(&imu_dev, ACCEL_CONFIG0_ACCEL_UI_FS_SEL_4_G);
    rc |= inv_imu_set_gyro_fsr(&imu_dev, GYRO_CONFIG0_GYRO_UI_FS_SEL_1000_DPS);
    SI_CHECK_RC(rc);

    /* ODR：200 Hz */
    rc |= inv_imu_set_accel_frequency(&imu_dev, ACCEL_CONFIG0_ACCEL_ODR_200_HZ);
    rc |= inv_imu_set_gyro_frequency(&imu_dev, GYRO_CONFIG0_GYRO_ODR_200_HZ);
    SI_CHECK_RC(rc);

    /* 硬件低通滤波带宽：ODR / 4 */
    rc |= inv_imu_set_accel_ln_bw(&imu_dev, IPREG_SYS2_REG_131_ACCEL_UI_LPFBW_DIV_4);
    rc |= inv_imu_set_gyro_ln_bw(&imu_dev, IPREG_SYS1_REG_172_GYRO_UI_LPFBW_DIV_4);
    SI_CHECK_RC(rc);

    /* LP 模式时钟选择 RCOSC */
    rc |= inv_imu_select_accel_lp_clk(&imu_dev, SMC_CONTROL_0_ACCEL_LP_CLK_RCOSC);
    SI_CHECK_RC(rc);

    /* 设置工作模式 */
    if (use_ln) {
        if (accel_en) {
            rc |= inv_imu_set_accel_mode(&imu_dev, PWR_MGMT0_ACCEL_MODE_LN);
        }
        if (gyro_en) {
            rc |= inv_imu_set_gyro_mode(&imu_dev, PWR_MGMT0_GYRO_MODE_LN);
        }
    } else {
        if (accel_en) {
            rc |= inv_imu_set_accel_mode(&imu_dev, PWR_MGMT0_ACCEL_MODE_LP);
        }
        if (gyro_en) {
            rc |= inv_imu_set_gyro_mode(&imu_dev, PWR_MGMT0_GYRO_MODE_LP);
        }
    }
    SI_CHECK_RC(rc);

    return rc;
}

extern "C" int bsp_IcmGetRawData(float accel_mg[3], float gyro_dps[3], float *temp_degc)
{
    int                   rc = 0;
    inv_imu_sensor_data_t d;

    rc |= inv_imu_get_register_data(&imu_dev, &d);
    SI_CHECK_RC(rc);

    accel_mg[0] = ((float)d.accel_data[0] * 4.0f) / 32.768f;
    accel_mg[1] = ((float)d.accel_data[1] * 4.0f) / 32.768f;
    accel_mg[2] = ((float)d.accel_data[2] * 4.0f) / 32.768f;
    gyro_dps[0] = ((float)d.gyro_data[0] * 1000.0f) / 32768.0f;
    gyro_dps[1] = ((float)d.gyro_data[1] * 1000.0f) / 32768.0f;
    gyro_dps[2] = ((float)d.gyro_data[2] * 1000.0f) / 32768.0f;
    *temp_degc  = 25.0f + ((float)d.temp_data / 128.0f);

    return 0;
}
