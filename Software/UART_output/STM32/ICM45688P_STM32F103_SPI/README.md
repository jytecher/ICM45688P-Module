# STM32F103 SPI 驱动示例

本工程通过 SPI 读取 ICM45688P 的三轴加速度、三轴角速度和温度，不包含姿态解算。

接线：CS=`PA2`，SCLK=`PB13`，MISO=`PB14`，MOSI=`PB15`；USART1 为 115200 8N1。使用 Keil MDK 打开 `USER` 目录中的工程文件，编译并烧录即可观察 `acc(mg)`、`gyro(dps)`、`temp(C)` 输出。

驱动结构、接口和默认传感器配置见 [ICM45688_example 总说明](../../README.md)。

---

> 技术支持与更多 IMU 模块资料、上位机下载，欢迎访问 **Jytecher（原JYTech）** 官网：[www.jytecher.com](https://www.jytecher.com) ｜ QQ 技术交流群：`1047015163`
