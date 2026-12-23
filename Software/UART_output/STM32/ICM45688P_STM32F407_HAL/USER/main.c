// Jytecher（原JYTech）ICM45688P 串口输出示例
// 官网: www.jytecher.com | QQ技术交流群: 1047015163
#include "sys.h"
#include "delay.h"
#include "usart.h"
#include "IMU.h"


// VCC--------5V或者3.3V都可以
// SPI 模式接线
// PA4 ------------------------CS
// PA5 ------------------------SCLK
// PA6------------------------MISO
// PA7------------------------MOSI

// IIC 接线
// PC1 ------------------------SCL
// PC2 ------------------------SDA
// Pin1(AD0/SDO) 注意：ICM45688P(v1.2板) 无板载上下拉，I2C 模式禁止悬空，
// 必须外接 VCC(0x69) 或 GND(0x68)！
// I2C 地址可在 icm45688p_port 中通过 ICM_I2C_ADDR 宏配置（ICM_I2C_ADDR_HIGH / ICM_I2C_ADDR_LOW）
// 模式选择需要在icm45688p_port.c里选择宏定义ICM_USE_HARD_SPI/ICM_USE_I2C
float accel_mg[3];
float gyro_dps[3];
float temperature_degc;

int main(void)
{
	
    HAL_Init();                   	//初始化HAL库    
    Stm32_Clock_Init(336,16,2,7);  	//设置时钟,168Mhz(内部HSI 16MHz,无需外部晶振)
	delay_init(168);               	//初始化延时函数
	uart_init(115200);             	//初始化USART

	if (IMU_Init() != 0)
	{
		printf("ICM45688P init failed\r\n");
		while (1) {}
	}

	delay_ms(100);

	printf("\r\n=========================================\r\n");
	printf("  Jytecher (formerly JYTech) ICM45688P Demo\r\n");
	printf("  Web: www.jytecher.com  QQ: 1047015163\r\n");
	printf("  Output: accel / gyro / temperature\r\n");
	printf("-----------------------------------------\r\n");
	printf("=========================================\r\n");

	while(1)
	{
		IMU_ReadData(accel_mg, gyro_dps, &temperature_degc);
		printf("acc(mg):%.2f\t%.2f\t%.2f\tgyro(dps):%.2f\t%.2f\t%.2f\ttemp(C):%.2f\r\n",
		       accel_mg[0], accel_mg[1], accel_mg[2],
		       gyro_dps[0], gyro_dps[1], gyro_dps[2], temperature_degc);
		delay_ms(20);
	}
}

