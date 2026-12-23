# ESP32-S3 ESP-IDF I2C 驱动示例（纯串口输出）

本工程基于 ESP-IDF（兼容 v4.4 / v5.x）与 TDK 官方 ICM45688P 驱动，通过硬件 I2C（`I2C_NUM_0`，400 kHz）读取 ICM45688P 的三轴加速度、三轴角速度和温度，以 50 Hz 频率通过串口输出文本数据，不包含姿态解算。

## 默认接线

| ESP32-S3 | ICM45688P 模块 | 说明 |
| --- | --- | --- |
| `3V3` | `VCC` | 供电（注意 IO 电平为 3.3V） |
| `GND` | `GND` | 共地 |
| `GPIO8` | `SDA` | I2C 数据线（需上拉电阻） |
| `GPIO9` | `SCL` | I2C 时钟线（400 kHz，需上拉电阻） |
| `3V3` | `CS` | I2C 模式需保持高电平（模块通常已默认上拉） |

Pin1（`AD0/SDO`）注意：**ICM-45688-P 模块采用 v1.2 硬件板，Pin1 无板载上下拉电阻**，I2C 模式下禁止悬空，必须外接 `3V3`（地址 `0x69`）或 `GND`（地址 `0x68`），并在 `icm45688p_port` 中通过 `ICM_I2C_ADDR` 宏选择 `ICM_I2C_ADDR_HIGH`（`0x69`）或 `ICM_I2C_ADDR_LOW`（`0x68`）。

## 编译与运行

在 ESP-IDF 终端进入本目录后执行：

```bash
idf.py set-target esp32s3
idf.py build
idf.py -p COMx flash monitor
```

默认控制台波特率为 `115200 8N1`。若开发板仅使用 ESP32-S3 原生 USB Serial/JTAG 口输出，可在 `idf.py menuconfig` 中将 `Component config -> ESP System Settings -> Channel for console output` 修改为 `USB Serial/JTAG Controller`。

驱动结构、默认传感器配置及协议说明见 [ICM45688_example 总说明](../../../../README.md)。

---

> 技术支持与更多 IMU 模块资料、上位机下载，欢迎访问 **Jytecher（原JYTech）** 官网：[www.jytecher.com](https://www.jytecher.com) ｜ QQ 技术交流群：`1047015163`
