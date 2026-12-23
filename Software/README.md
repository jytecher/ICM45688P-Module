# ICM-45688-P (ICM45688P) 示例工程（Jytecher / 原JYTech）

> **Jytecher（原JYTech）** 专注高精度 MEMS 陀螺仪与惯性导航（IMU / AHRS）模块研发。
> 更多产品手册、上位机软件与示例更新请访问官网：**[www.jytecher.com](https://www.jytecher.com)** ｜ QQ 技术交流群：**`1047015163`**

本目录提供 **ICM-45688-P** 在 MSPM0、STM32、ESP32-S3 和 Arduino 平台上的参考工程，并按串口输出格式分为两个版本：

- `UART_output/`（纯串口输出）：通过串口输出可直接阅读的文本数据。
- `JYTechStudio_output/`（Jytecher（原JYTech）上位机输出）：通过串口输出 **JYTech AHRS Studio** 可解析的 56 字节二进制数据帧。

两个目录中的传感器初始化、I2C/SPI 驱动和硬件接线方式保持一致，区别仅在应用层串口输出格式。请勿使用普通串口助手的文本模式查看上位机二进制版本，否则会显示乱码。

## 支持的工程

| 平台 | 开发环境 | 接口 |
| --- | --- | --- |
| MSPM0G3507 | Code Composer Studio | I2C、SPI |
| MSPM0G3507 | Keil MDK | I2C、SPI |
| STM32F103 | Keil MDK | I2C、SPI |
| STM32F407 | Keil MDK/HAL | 由工程配置选择 |
| ESP32-S3 | PlatformIO (Arduino) | I2C、SPI |
| ESP32-S3 | ESP-IDF | I2C、SPI |
| Arduino | Arduino IDE | I2C |

各子工程的具体接线和导入方法见其内部 `README.md`。

## 模块硬件说明（v1.2 板）与 I2C Pin1 (`AD0`) 接线及宏配置

> [!IMPORTANT]
> **ICM-45688-P 模块采用 v1.2 硬件底板，`Pin1 (AD0 / SDO)` 引脚无板载上下拉电阻！**
> 在 **I2C 模式**下，`Pin1 (AD0)` **禁止悬空**，必须由外部手动连接固定电平以确定 7 位从机地址：

| `Pin1 (AD0 / SDO)` 外接电平 | 7 位 I2C 地址 | 代码配置宏 |
| --- | :---: | --- |
| 接 `3V3`（高电平） | `0x69` | `#define ICM_I2C_ADDR ICM_I2C_ADDR_HIGH`（默认） |
| 接 `GND`（低电平） | `0x68` | `#define ICM_I2C_ADDR ICM_I2C_ADDR_LOW` |

- **代码宏配置方式**：所有 I2C / 混合工程均在 `icm45688p_port.c`（或 `icm45688p_port.cpp` / `icm45688p.ino`）顶部提供了统一的宏定义，按实际 `Pin1(AD0)` 接线二选一即可（也支持通过编译器 `-DICM_I2C_ADDR=0x68` 覆盖）：
  ```c
  #define ICM_I2C_ADDR_LOW   0x68U  /* Pin1(AD0) 接 GND */
  #define ICM_I2C_ADDR_HIGH  0x69U  /* Pin1(AD0) 接 VCC(3.3V) */
  #define ICM_I2C_ADDR       ICM_I2C_ADDR_HIGH
  ```
- **SPI 模式**：`Pin1` 作为 `MISO (SDO)` 直连主控 SPI MISO，无需额外上下拉。

## ICM-45688-P 关键参数与官方手册勘误说明

依据 TDK `DS-000486 Rev 0.2` 原厂手册及硬件实测勘误报告（见 `../ICM45688P-Investigation2/`），ICM-45688-P 与 ICM-45686 在数字寄存器架构和功能集上完全同源，但使用 `DS-000486 Rev 0.2` 手册进行二次开发时务必注意以下实测已修正的要点（本目录驱动均已正确适配）：

1. **`WHO_AM_I` 寄存器 (`0x72`)**：ICM-45688-P 的复位值为 **`0xE7`**（区别于 ICM-45686 的 `0xE9`），驱动中已统一更新为 `INV_IMU_WHOAMI = 0xE7`。
2. **间接寄存器访问地址 (`0x7C` / `0x7D`)**：`DS-000486 v0.2` 手册将 `0x7C` 与 `0x7D` 顺序写反。实测与 TDK 官方驱动一致：**`0x7C` 为 `IREG_ADDR_15_8`（高 8 位），`0x7D` 为 `IREG_ADDR_7_0`（低 8 位）**；写间接寄存器须按 `[0x7C, addr_hi, addr_lo, data]` 写入并等待 `>= 4 µs`。
3. **默认数据字节序（Little Endian）**：芯片上电/软复位后 `SREG_CTRL (0xA267) = 0x00`，加速度计、陀螺仪、温度及 `FIFO_COUNT` 均为**小端序**（低字节在前、高字节在后），而非手册表格中标注的大端序。本目录驱动通过 `inv_imu_get_endianness()` 自动适配，Arduino 示例也已统一修正为小端序解析。
4. **`SMC_CONTROL_0 (0xA258)` 复位值**：实测复位值为 `0x60`（`ACCEL_LP_CLK_SEL = 0`），并非 v0.2 手册标注的 `0x10`。本目录驱动通过读-改-写配置 `SMC_CONTROL_0_ACCEL_LP_CLK_RCOSC`，保留高位保留位不变。
5. **满量程与 ODR 能力**：实测支持完整 **5 档加速度计（±2g ~ ±32g）** 与 **9 档陀螺仪（±15.625 ~ ±4000 dps）**；本目录示例默认配置为加速度 `±4g`、陀螺仪 `±1000 dps`、ODR `200 Hz`、硬件 LPF `ODR/4`、低噪声模式。
6. **SPI / I2C 接口互斥**：上电后一旦通过某一总线通信，芯片会锁定在该接口模式；如需在不断电情况下切换 SPI 与 I2C，须先通过当前有效接口写 `REG_MISC2 (0x7F) = 0x02` 执行软复位。

## 纯串口输出 (`UART_output/`)

默认使用 `115200 8N1`，周期输出以下物理量：

- 三轴加速度，单位 `mg`
- 三轴角速度，单位 `°/s`
- 温度，单位 `°C`

该版本适合使用串口助手观察数据、验证传感器接线和移植底层驱动。

## Jytecher（原JYTech）上位机输出 (`JYTechStudio_output/`)

上位机版本默认使用 `115200 8N1`，不输出启动提示或调试文本，只连续发送固定 56 字节二进制帧。该帧协议与 ICM45686 评估板完全一致，在 **JYTech AHRS Studio** 启动时选择 **ICM45686 / ICM45688P** 产品配置即可解析。

### 帧格式

| 偏移 | 字段 | 类型 | 说明 |
| --- | --- | --- | --- |
| 0~1 | 帧头 | `uint8_t[2]` | 固定 `AA 55` |
| 2 | 数据类型 | `uint8_t` | 固定 `02` |
| 3 | 长度 | `uint8_t` | 固定 `36`（十进制 54） |
| 4~9 | Accel X/Y/Z | `int16_t × 3` | 小端序，`2048 LSB/g` |
| 10~15 | Gyro X/Y/Z | `int16_t × 3` | 小端序，`16.4 LSB/(°/s)` |
| 16~27 | Roll/Pitch/Yaw | `float × 3` | 示例不执行姿态融合，固定填 `0.0f` |
| 28~29 | Temperature | `int16_t` | 小端序，实际温度为数值除以 100，单位 `°C` |
| 30~41 | Raw Accel X/Y/Z | `float × 3` | 小端序，单位 `g` |
| 42~53 | Raw Gyro X/Y/Z | `float × 3` | 小端序，单位 `°/s` |
| 54 | 校验和 | `uint8_t` | 字节 2~53 的累加和低 8 位 |
| 55 | 帧尾 | `uint8_t` | 固定 `5A` |

完整协议及下行命令定义见仓库根目录的 [`communication_protocol.md`](../communication_protocol.md)。

### 输出频率

各工程沿用原示例循环周期：

- MSPM0 CCS：约 20 Hz
- MSPM0 Keil、STM32F103：约 100 Hz
- STM32F407、ESP32-S3、Arduino：约 50 Hz

这些示例仅负责采集 ICM-45688-P 并向上位机发送加速度、角速度和温度，不包含 G356 固件中的校准、Mahony 姿态融合、Flash 配置或下行控制命令处理。

## 使用注意

1. 根据硬件连接选择正确的 I2C 或 SPI 工程；I2C 模式下请务必将 v1.2 模块 `Pin1(AD0)` 外接 `3V3` 或 `GND`，并核对 `ICM_I2C_ADDR` 宏配置。
2. 确认串口波特率为 115200。
3. 上位机版本必须以二进制方式发送完整数据帧，不要在同一串口插入 `printf`、`Serial.print` 等文本。
4. 所有多字节字段均按小端序发送，目标 MCU 和上位机需使用 IEEE 754 单精度浮点格式。
5. 修改量程后必须同步调整加速度和角速度换算系数，否则上位机显示值会不正确。

## MSPM0 Keil SPI 与 XDS110 烧录

Keil SPI 示例位于 `JYTechStudio_output/MSPM0/KEIL/icm45688p_SPI/icm45688p_SPI/keil/`，其应用层、SPI 驱动、IMU 驱动及 `empty.syscfg` 与 CCS SPI 示例保持一致。

Keil 自带的 TI XDS/CMSIS-DAP 插件在部分 XDS110 环境中无法识别探针。该工程已配置为在 **F7（Build）** 成功后自动调用 TI UniFlash 完成写入、校验、系统复位和运行。请勿使用 **F8** 下载。

默认要求 UniFlash 安装在 `C:\ti\uniflash_9.2.0`。如安装在其他目录，请设置环境变量 `UNIFLASH_ROOT` 为 UniFlash 根目录。详细说明见 Keil 工程内的 `KEIL_XDS110_FLASH.md`。

## ESP32-S3 示例工程

ESP32-S3 示例同时提供 **PlatformIO (Arduino)** 和 **ESP-IDF** 两套工程，分别位于：

- 纯串口输出：`UART_output/ESP32S3/PlatformIO/` 与 `UART_output/ESP32S3/ESP_IDF/`
- Jytecher（原JYTech）上位机输出：`JYTechStudio_output/ESP32S3/PlatformIO/` 与 `JYTechStudio_output/ESP32S3/ESP_IDF/`

每套工程均拆分为独立的 SPI（`ICM45688P_ESP32S3_SPI`）和 I2C（`ICM45688P_ESP32S3_IIC`）子工程，复用 TDK 官方驱动（已适配 `WHO_AM_I = 0xE7`），默认引脚如下：

- **SPI（`SPI2_HOST` / FSPI，8 MHz，Mode 3）**：CS=`GPIO10`，MOSI=`GPIO11`，SCLK=`GPIO12`，MISO=`GPIO13`
- **I2C（`I2C_NUM_0`，400 kHz）**：SDA=`GPIO8`，SCL=`GPIO9`，`Pin1(AD0)` 须外接 `3V3`（`0x69`）或 `GND`（`0x68`）并通过 `ICM_I2C_ADDR` 宏配置

ESP-IDF 的上位机版本已通过 `sdkconfig.defaults` 关闭启动与系统日志，并通过 `UART0` 直接写入原始二进制帧，避免 `stdout` 的换行符转换破坏帧格式。详细编译与烧录方法见各子工程内的 `README.md`。

---

## 关于 Jytecher（原JYTech）与技术支持

- **官方网站**：[https://www.jytecher.com](https://www.jytecher.com)（获取最新 IMU/AHRS 模块资料、上位机软件与 SDK）
- **QQ 技术交流群**：`1047015163`（欢迎进群交流驱动移植、姿态解算与硬件选型）
