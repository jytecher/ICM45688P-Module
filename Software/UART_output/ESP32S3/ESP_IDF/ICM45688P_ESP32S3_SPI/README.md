# ESP32-S3 ESP-IDF SPI 驱动示例（纯串口输出）

本工程基于 ESP-IDF（兼容 v4.4 / v5.x）与 TDK 官方 ICM45688P 驱动，通过硬件 SPI（`SPI2_HOST` / FSPI）读取 ICM45688P 的三轴加速度、三轴角速度和温度，以 50 Hz 频率通过串口输出文本数据，不包含姿态解算。

## 默认接线

| ESP32-S3 | ICM45688P 模块 | 说明 |
| --- | --- | --- |
| `3V3` | `VCC` | 供电（注意 IO 电平为 3.3V） |
| `GND` | `GND` | 共地 |
| `GPIO10` | `CS` | SPI 片选（低有效） |
| `GPIO11` | `MOSI` / `SDI` | SPI 主发从收 |
| `GPIO12` | `SCLK` | SPI 时钟（8 MHz，Mode 3） |
| `GPIO13` | `MISO` / `SDO` | SPI 主收从发 |

引脚可在 [`main/icm45688p_port.c`](main/icm45688p_port.c) 顶部宏中修改。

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
