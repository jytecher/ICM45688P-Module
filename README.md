# ICM-45688-P 6-Axis IMU Module — Jytecher (formerly JYTech)

[中文](#中文说明) | [English](#english)

## 中文说明

> **关于我们**：本项目由 **深圳市龙岗区矩誉科技工作室 — Jytecher（原JYTech）** 开源维护，专注高精度 MEMS 陀螺仪与惯性导航（IMU / AHRS）模块研发。
> - **官方网站**：[https://www.jytecher.com](https://www.jytecher.com)（最新产品手册、勘误报告、SDK 与上位机下载）
> - **QQ 技术交流群**：`1047015163`（工程师在线答疑、群文件资料下载、驱动移植与电赛交流）
> - **官方淘宝购买**：淘宝搜索 **`JYTech`**

基于 TDK InvenSense **ICM-45688-P**（芯片表面丝印 `I458P`，`WHO_AM_I = 0xE7`）的高精度六轴 MEMS 纯传感器模块资料与驱动示例仓库，提供最新用户手册、原厂数据手册、**Jytecher 实验室实测勘误报告**、**JYTech AHRS Studio** 上位机安装包，以及覆盖 **STM32 / MSPM0 / ESP32-S3 / Arduino** 的完整 I²C 与 SPI 示例工程。

> **重要提示**：
> 1. 本模块为**纯传感器转接板**（无板载 MCU），示例程序输出三轴加速度、三轴角速度与温度，不包含姿态融合算法；如需免算法直出欧拉角，欢迎了解我们的 **G356 六轴 AHRS 姿态模块**（[GitHub](https://github.com/jytecher/G356) ｜ [Gitee](https://gitee.com/jytecher/g356)）。
> 2. **开发 ICM-45688-P 必读勘误报告**：目前公开的 TDK 原厂手册 [`DS-000486_ICM-45688-P_v0.2.pdf`](DS-000486_ICM-45688-P_v0.2.pdf) 存在 **7 项致命级（P0）错误**与 **6 项重要级（P1）错误**（包括 `0x7C/0x7D` 间接寄存器地址高低字节写反、默认小端序遗漏、`0x2C/0x2D`、`20-byte FIFO` 高低半字节画反、`0x31 IOC_PAD_SCENARIO_OVRD` 缺失等），**请务必同步配合本仓库提供的 [`ICM-45688-P_数据手册勘误报告.pdf`](ICM-45688-P_%E6%95%B0%E6%8D%AE%E6%89%8B%E5%86%8C%E5%8B%98%E8%AF%AF%E6%8A%A5%E5%91%8A.pdf) 进行开发与排错！**

---

## 模块特点与 v1.2 接线须知

- **核心器件**：TDK InvenSense `ICM-45688-P`（`0x72 WHO_AM_I = 0xE7`，实测陀螺白噪声 `3.52 ~ 3.75 mdps/√Hz`，加速度噪声 `60.0 ~ 65.1 µg/√Hz`，与 ICM-45686 寄存器架构同源）。
- **紧凑邮票孔底板（v1.2）**：`15.2 mm × 12.7 mm` 深蓝沉金邮票孔 + 2.54 mm 通孔兼容设计，与早期 ICM45686 v1.0 尺寸和引脚 100% 兼容、可直接原位替换。
- **电源与电平**：`VIN` 支持 `3.3 V ~ 12 V`（推荐 `5 V`），内置低噪声 3.3 V LDO 与 `-20 V` 防反接保护；**所有数字通信引脚仅支持 3.3 V 逻辑电平**。
- **I²C 模式 `Pin 1 (AD0/MISO)` 必看**：
  - **ICM45688P 均采用 v1.2 邮票孔板，取消了芯片 Pin 1（`AD0/MISO`）的板载上拉电阻**以保证高速 SPI 信号纯净。
  - **I²C 模式下切勿悬空 `AD0/MISO`**，必须外接 **`3V3`**（7 位地址 `0x69`）或 **`GND`**（7 位地址 `0x68`）。
  - 本仓库所有 I²C 示例工程均在移植层顶部提供统一宏配置：
    ```c
    #define ICM_I2C_ADDR_LOW   0x68U  // Pin1(AD0) 接 GND
    #define ICM_I2C_ADDR_HIGH  0x69U  // Pin1(AD0) 接 3.3V
    #define ICM_I2C_ADDR       ICM_I2C_ADDR_HIGH
    ```

## 仓库结构

```text
.
├── Jytecher_ICM4568_传感器模块用户手册.pdf          # 最新 V2.0 双型号用户手册（硬件规格、v1.0/v1.2 对比与上手指南）
├── ICM-45688-P_数据手册勘误报告.pdf                 # Jytecher 实验室实测勘误报告（开发必读！）
├── DS-000486_ICM-45688-P_v0.2.pdf                  # TDK 原厂数据手册（需配合勘误报告使用）
├── Software/
│   ├── UART_output/                                 # 纯串口可读文本输出示例（STM32 / MSPM0 / ESP32-S3 / Arduino）
│   ├── JYTechStudio_output/                         # JYTech AHRS Studio 56 字节二进制帧输出示例
│   └── README.md                                    # 全平台示例说明、接线表与数据帧定义
├── Tools/
│   ├── JYTechAhrsStudio_v1.6.19_Setup.exe           # 最新 JYTech AHRS Studio v1.6.19 上位机安装包
│   └── JYTech_AHRS_Studio_通讯协议_V1.2.pdf          # 最新 V1.2 上位机通讯协议文档
├── 最新发布资料.md                                   # 完整资料下载索引
├── 技术交流群1047015163.txt                          # 技术支持群信息
└── 产品购买：淘宝搜索【JYTech】.txt                   # 官方淘宝购买提示
```

## 支持平台（`Software/`，均已适配 ICM-45688-P）

| 平台 | 开发环境 | 通信接口 | 输出模式 |
| --- | --- | --- | --- |
| **STM32F103** | Keil MDK | 独立 I²C / SPI 工程 | `UART_output` / `JYTechStudio_output` |
| **STM32F407** | Keil MDK (HAL) | 宏切换 I²C / SPI | `UART_output` / `JYTechStudio_output` |
| **MSPM0G3507** | TI CCS / Keil MDK | 独立 I²C / SPI 工程 | `UART_output` / `JYTechStudio_output` |
| **ESP32-S3** | PlatformIO (Arduino) | 独立 I²C / SPI 工程 | `UART_output` / `JYTechStudio_output` |
| **ESP32-S3** | ESP-IDF (v4.4 / v5.x) | 独立 I²C / SPI 工程 | `UART_output` / `JYTechStudio_output` |
| **Arduino** | Arduino IDE | 单文件 I²C (`icm45688p.ino`) | `UART_output` / `JYTechStudio_output` |

所有示例底层均已适配 `WHO_AM_I = 0xE7`、正确的 `0x7C/0x7D` 间接寄存器写入序列及可配置 `ICM_I2C_ADDR` 宏，详见 [`Software/README.md`](Software/README.md)。

## 快速开始

1. 先阅读 [`Jytecher_ICM4568_传感器模块用户手册.pdf`](Jytecher_ICM4568_%E4%BC%A0%E6%84%9F%E5%99%A8%E6%A8%A1%E5%9D%97%E7%94%A8%E6%88%B7%E6%89%8B%E5%86%8C.pdf) 与 [`ICM-45688-P_数据手册勘误报告.pdf`](ICM-45688-P_%E6%95%B0%E6%8D%AE%E6%89%8B%E5%86%8C%E5%8B%98%E8%AF%AF%E6%8A%A5%E5%91%8A.pdf)。
2. 根据需求选择 [`Software/UART_output/`](Software/UART_output/)（文本串口助手 `115200 8N1`）或 [`Software/JYTechStudio_output/`](Software/JYTechStudio_output/)（连接 **JYTech AHRS Studio** 实时看波形、录 CSV）。
3. 接线时注意：I²C 模式必须将 `AD0/MISO` 接 `3V3`（`0x69`）或 `GND`（`0x68`），并与代码中的 `ICM_I2C_ADDR` 宏保持一致；所有 IO 仅支持 `3.3 V`。
4. Windows 上位机请安装 [`Tools/JYTechAhrsStudio_v1.6.19_Setup.exe`](Tools/JYTechAhrsStudio_v1.6.19_Setup.exe)。

## 开源许可与技术支持

- **驱动示例与文档**：原创部分基于 `MIT License` 开源；仓库中的 TDK InvenSense 驱动、CMSIS 及各 MCU 厂商库适用各自原始许可条款。
- **研发单位**：深圳市龙岗区矩誉科技工作室（Jytecher，原JYTech）
- **官方网站**：[https://www.jytecher.com](https://www.jytecher.com)
- **QQ 技术交流群**：`1047015163`
- **淘宝官方店铺**：淘宝搜索 **`JYTech`**
- **仓库镜像**：[GitHub](https://github.com/jytecher/ICM45688P-Module) ｜ [Gitee](https://gitee.com/Jytecher/icm45688-p-gyro-module)

---

## English

### About Jytecher (formerly JYTech)

Maintained by **Shenzhen Longgang Juyu Technology Studio — Jytecher (formerly JYTech)**, specializing in high-precision MEMS IMU / AHRS sensor modules.

- **Official Website**: [https://www.jytecher.com](https://www.jytecher.com)
- **QQ Technical Support Group**: `1047015163`
- **Official Taobao Store**: Search **`JYTech`** on Taobao

### Overview

Documentation, lab-verified datasheet errata, host tools, and multi-platform I²C/SPI driver examples for the **Jytecher ICM-45688-P** 6-axis MEMS IMU breakout module (`15.2 mm × 12.7 mm` v1.2 castellated PCB, `WHO_AM_I = 0xE7`, 3.3 V LDO with `-20 V` reverse-polarity protection, 3.3 V digital logic).

- **Critical Errata Notice**: TDK's early [`DS-000486_ICM-45688-P_v0.2.pdf`](DS-000486_ICM-45688-P_v0.2.pdf) contains 7 P0 and 6 P1 errors (including swapped `0x7C/0x7D` indirect register address bytes, missing default little-endian `SREG_CTRL`, inverted 20-byte FIFO nibbles, and omitted `0x31 IOC_PAD_SCENARIO_OVRD`). Always read **[`ICM-45688-P_数据手册勘误报告.pdf`](ICM-45688-P_%E6%95%B0%E6%8D%AE%E6%89%8B%E5%86%8C%E5%8B%98%E8%AF%AF%E6%8A%A5%E5%91%8A.pdf)** alongside the datasheet.
- **v1.2 I²C `AD0` Requirement**: The v1.2 board removes the pull-up resistor on Pin 1 (`AD0/MISO`). In I²C mode, explicitly tie `AD0/MISO` to `3V3` (`0x69`) or `GND` (`0x68`) and match `ICM_I2C_ADDR` in code.
- **Supported Platforms**: STM32F103, STM32F407, MSPM0G3507 (CCS & Keil), ESP32-S3 (PlatformIO & ESP-IDF), and Arduino — supporting both plain UART (`UART_output/`) and **JYTech AHRS Studio** 56-byte binary frames (`JYTechStudio_output/`).
- **Latest Host Software**: [`Tools/JYTechAhrsStudio_v1.6.19_Setup.exe`](Tools/JYTechAhrsStudio_v1.6.19_Setup.exe).
