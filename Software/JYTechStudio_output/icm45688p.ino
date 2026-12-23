// Jytecher（原JYTech）ICM-45688-P Arduino I2C 上位机二进制帧输出示例
// 官网: www.jytecher.com | QQ技术交流群: 1047015163

#include <Wire.h>
#include <string.h>

// =========================================================================
// I2C 7位从机地址宏配置（由模块 Pin1/AD0 引脚电平决定）
// 硬件注意：
//   - ICM-45688-P 模块采用 v1.2 硬件板，Pin1(AD0/SDO) 无板载上下拉电阻！
//   - I2C 模式下 Pin1(AD0) 禁止悬空，必须手动外接 VCC(3.3V) 选 0x69 或外接 GND 选 0x68！
//   - I2C 模式下 AP_CS(CS) 需保持高电平（模块默认上拉）。
// =========================================================================
#define ICM_I2C_ADDR_LOW   0x68  // Pin1(AD0) 接 GND
#define ICM_I2C_ADDR_HIGH  0x69  // Pin1(AD0) 接 VCC(3.3V)
#ifndef ICM_I2C_ADDR
#define ICM_I2C_ADDR       ICM_I2C_ADDR_HIGH  // 按实际 AD0 接线二选一
#endif

#define WHO_AM_I_REG       0x72
#define EXPECTED_WHO_AM_I  0xE7  // ICM-45688-P 实测与手册 WHO_AM_I 为 0xE7

// Bank 0 直接寄存器地址（上电默认小端序 Little Endian，见 SREG_CTRL 0xA267）
#define ACCEL_DATA_X1_UI   0x00
#define GYRO_DATA_X1_UI    0x06
#define TEMP_DATA1_UI      0x0C

#define PWR_MGMT0          0x10  // 加速度计/陀螺仪电源模式
#define ACCEL_CONFIG0      0x1B  // 加速度计量程与 ODR
#define GYRO_CONFIG0       0x1C  // 陀螺仪量程与 ODR

// 间接寄存器访问口（勘误注意：实测 0x7C = IREG_ADDR_15_8 高字节，0x7D = IREG_ADDR_7_0 低字节，
// DS-000486 v0.2 手册将 0x7C/0x7D 顺序写反，必须以 0x7C=高字节、0x7D=低字节单次 Burst 写入）
#define IREG_ADDR_15_8     0x7C
#define IPREG_SYS2_REG_131 0xA583  // 加速度计 UI 低通滤波带宽（IPREG_SYS2 + 0x83）
#define IPREG_SYS1_REG_172 0xA4AC  // 陀螺仪 UI 低通滤波带宽（IPREG_SYS1 + 0xAC）

#define ACC_SENSITIVITY_MG (4.0f / 32.768f)       // ±4g -> mg/LSB
#define GYRO_SENSITIVITY   (1000.0f / 32768.0f)   // ±1000 dps -> dps/LSB

int16_t ax, ay, az, gx, gy, gz, temp_raw;

void writeReg(uint8_t address, uint8_t subAddress, uint8_t data) {
  Wire.beginTransmission(address);
  Wire.write(subAddress);
  Wire.write(data);
  Wire.endTransmission();
}

void writeIreg(uint8_t address, uint16_t iregAddr, uint8_t data) {
  // 按实测勘误要求：单次 Burst 写入 [0x7C, addr_hi, addr_lo, data]，随后等待 >= 4 us
  Wire.beginTransmission(address);
  Wire.write(IREG_ADDR_15_8);
  Wire.write((uint8_t)((iregAddr >> 8) & 0xFF));
  Wire.write((uint8_t)(iregAddr & 0xFF));
  Wire.write(data);
  Wire.endTransmission();
  delayMicroseconds(10);
}

uint8_t readReg(uint8_t address, uint8_t subAddress) {
  uint8_t data = 0;
  Wire.beginTransmission(address);
  Wire.write(subAddress);
  if (Wire.endTransmission(false) != 0) {
    return 0;
  }
  if (Wire.requestFrom(address, (uint8_t)1) == 1) {
    data = Wire.read();
  }
  return data;
}

void readRegs(uint8_t address, uint8_t subAddress, uint8_t count, uint8_t data[]) {
  uint8_t i = 0;
  Wire.beginTransmission(address);
  Wire.write(subAddress);
  if (Wire.endTransmission(false) != 0) {
    return;
  }
  Wire.requestFrom(address, count);
  while (Wire.available() && i < count) {
    data[i++] = Wire.read();
  }
}

void ICM45688P_getacc(int16_t* x, int16_t* y, int16_t* z) {
  uint8_t buffer[6] = {0};
  readRegs(ICM_I2C_ADDR, ACCEL_DATA_X1_UI, 6, buffer);
  // 上电默认 Little Endian：低字节在前，高字节在后
  *x = (int16_t)((buffer[1] << 8) | buffer[0]);
  *y = (int16_t)((buffer[3] << 8) | buffer[2]);
  *z = (int16_t)((buffer[5] << 8) | buffer[4]);
}

void ICM45688P_getgyro(int16_t* x, int16_t* y, int16_t* z) {
  uint8_t buffer[6] = {0};
  readRegs(ICM_I2C_ADDR, GYRO_DATA_X1_UI, 6, buffer);
  *x = (int16_t)((buffer[1] << 8) | buffer[0]);
  *y = (int16_t)((buffer[3] << 8) | buffer[2]);
  *z = (int16_t)((buffer[5] << 8) | buffer[4]);
}

void sendJytecherFrame() {
  uint8_t frame[56] = {0};
  int16_t accel_frame[3];
  int16_t gyro_frame[3];
  float accel_g[3] = {
    ax * ACC_SENSITIVITY_MG / 1000.0f,
    ay * ACC_SENSITIVITY_MG / 1000.0f,
    az * ACC_SENSITIVITY_MG / 1000.0f
  };
  float gyro_dps[3] = {
    gx * GYRO_SENSITIVITY,
    gy * GYRO_SENSITIVITY,
    gz * GYRO_SENSITIVITY
  };
  int16_t temperature = (int16_t)((25.0f + (float)temp_raw / 128.0f) * 100.0f);
  uint8_t checksum = 0;

  for (uint8_t i = 0; i < 3; i++) {
    accel_frame[i] = (int16_t)(accel_g[i] * 2048.0f);
    gyro_frame[i] = (int16_t)(gyro_dps[i] * 16.4f);
  }
  frame[0] = 0xAA;
  frame[1] = 0x55;
  frame[2] = 0x02;
  frame[3] = 0x36;
  memcpy(&frame[4], accel_frame, sizeof(accel_frame));
  memcpy(&frame[10], gyro_frame, sizeof(gyro_frame));
  memcpy(&frame[28], &temperature, sizeof(temperature));
  memcpy(&frame[30], accel_g, sizeof(accel_g));
  memcpy(&frame[42], gyro_dps, sizeof(gyro_dps));
  for (uint8_t i = 2; i <= 53; i++) checksum += frame[i];
  frame[54] = checksum;
  frame[55] = 0x5A;
  Serial.write(frame, sizeof(frame));
}

void setup() {
  Serial.begin(115200);
  Wire.begin();
  Wire.setClock(400000);
  delay(100);

  // I2C 上电首次通信可能 NACK（AN-000364），读取失败时重试一次
  uint8_t whoAmI = readReg(ICM_I2C_ADDR, WHO_AM_I_REG);
  if (whoAmI != EXPECTED_WHO_AM_I) {
    whoAmI = readReg(ICM_I2C_ADDR, WHO_AM_I_REG);
  }
  if (whoAmI != EXPECTED_WHO_AM_I) {
    while (1) {
      delay(1000);
    }
  }

  writeReg(ICM_I2C_ADDR, ACCEL_CONFIG0, 0x38);            // 加速度计 ±4g (0b011), 200 Hz ODR (0b1000)
  writeIreg(ICM_I2C_ADDR, IPREG_SYS2_REG_131, 0x01);      // 加速度计 UI LPF = ODR / 4

  writeReg(ICM_I2C_ADDR, GYRO_CONFIG0, 0x28);             // 陀螺仪 ±1000 dps (0b0010), 200 Hz ODR (0b1000)
  writeIreg(ICM_I2C_ADDR, IPREG_SYS1_REG_172, 0x01);      // 陀螺仪 UI LPF = ODR / 4

  writeReg(ICM_I2C_ADDR, PWR_MGMT0, 0x0F);                // 陀螺仪和加速度计均进入 Low Noise 模式
  delay(50);
}

void loop() {
  ICM45688P_getacc(&ax, &ay, &az);
  ICM45688P_getgyro(&gx, &gy, &gz);

  uint8_t temp_buffer[2] = {0};
  readRegs(ICM_I2C_ADDR, TEMP_DATA1_UI, 2, temp_buffer);
  // 勘误修正：上电默认 Little Endian，温度寄存器同样低字节在前、高字节在后
  temp_raw = (int16_t)((temp_buffer[1] << 8) | temp_buffer[0]);

  sendJytecherFrame();
  delay(20);  // 约 50 Hz
}
