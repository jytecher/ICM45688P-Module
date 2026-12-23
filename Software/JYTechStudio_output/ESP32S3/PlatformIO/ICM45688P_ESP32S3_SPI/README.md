# ESP32-S3 PlatformIO SPI 驱动示例（Jytecher（原JYTech）上位机输出）

本工程基于 PlatformIO（Arduino 框架）与 TDK 官方 ICM45688P 驱动，通过硬件 SPI（FSPI / SPI2）读取 ICM45688P 的三轴加速度、三轴角速度和温度，以 50 Hz 频率通过串口连续发送 JYTech AHRS Studio 56 字节二进制帧，不包含姿态解算。

## 默认接线

| ESP32-S3 | ICM45688P 模块 | 说明 |
| --- | --- | --- |
| `3V3` | `VCC` | 供电（注意 IO 电平为 3.3V） |
| `GND` | `GND` | 共地 |
| `GPIO10` | `CS` | SPI 片选（低有效） |
| `GPIO11` | `MOSI` / `SDI` | SPI 主发从收 |
| `GPIO12` | `SCLK` | SPI 时钟（8 MHz，Mode 3） |
| `GPIO13` | `MISO` / `SDO` | SPI 主收从发 |

引脚可在 [`src/icm45688p_port.cpp`](src/icm45688p_port.cpp) 顶部宏中修改。

## 编译与使用

1. 使用 VS Code + PlatformIO 打开本目录，或在终端执行：
   ```bash
   pio run
   pio run -t upload
   ```
2. 打开 **JYTech AHRS Studio**，启动时选择 **ICM45688P** 产品，串口波特率设为 `115200 8N1` 即可实时查看三轴加速度、角速度和温度曲线。
3. 本工程输出为纯二进制数据帧，请勿使用普通串口助手的文本模式查看，也不要向串口添加 `Serial.print` 等调试文本。
4. 若开发板仅通过 ESP32-S3 原生 USB 口连接电脑（未走 UART0 串口芯片），请取消 `platformio.ini` 中 `ARDUINO_USB_MODE` 与 `ARDUINO_USB_CDC_ON_BOOT` 两行注释。

完整协议及默认传感器配置见 [ICM45688_example 总说明](../../../../README.md)。

---

> 技术支持与更多 IMU 模块资料、上位机下载，欢迎访问 **Jytecher（原JYTech）** 官网：[www.jytecher.com](https://www.jytecher.com) ｜ QQ 技术交流群：`1047015163`
