# STM32F103 IIC 驱动示例

本工程通过 IIC 读取 ICM45688P 的三轴加速度、三轴角速度和温度，不包含姿态解算。

接线：SCL=`PB6`，SDA=`PB7`；USART1 为 115200 8N1。使用 Keil MDK 打开 `USER` 目录中的工程文件，编译并烧录即可观察 `acc(mg)`、`gyro(dps)`、`temp(C)` 输出。

驱动结构、接口和默认传感器配置见 [ICM45688_example 总说明](../../README.md)。

Pin1（`AD0/SDO`）注意：**ICM-45688-P 模块采用 v1.2 硬件板，Pin1 无板载上下拉电阻**，I2C 模式下禁止悬空，必须外接 `3V3`（地址 `0x69`）或 `GND`（地址 `0x68`），并在 `icm45688p_port` 中通过 `ICM_I2C_ADDR` 宏选择 `ICM_I2C_ADDR_HIGH`（`0x69`）或 `ICM_I2C_ADDR_LOW`（`0x68`）。

---

> 技术支持与更多 IMU 模块资料、上位机下载，欢迎访问 **Jytecher（原JYTech）** 官网：[www.jytecher.com](https://www.jytecher.com) ｜ QQ 技术交流群：`1047015163`
