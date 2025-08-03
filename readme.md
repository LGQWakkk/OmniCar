## 麦轮全向移动平台驱动板

电机驱动芯片使用BDR6127，输入电压范围：3V-18V，最大持续电流5A，峰值8A。

### 电流检测

支持使用芯片INA180A3IDBVR或者INA180A2IDBVR

电压放大倍率分别为100V/V和50V/V

|       | 50V/V       | 100V/V     |
| ----- | ----------- | ---------- |
| 5mΩ   | 66mV  13.2A | 33mV  6.6A |
| 1mΩ   | 66mV  66A   | 33mV  33A  |
| 0.5mΩ | 66mV  132A  | 33mV  66A  |

### 传感器

温湿度传感器AHT10 (I2C3)

惯性测量单元LSM6DS3 (SPI2)

气压计BMP280 (I2C3)

### 引出接口

UART1 UART2 UART6

I2C1 I2C3

SPI2

SWD调试接口

### PWM输出

TIM3 CH1-CH4

TIM2 CH1-CH2

TIM5 CH1-CH2

### 用户接口

三个LED LED1(Red) LED2(Green) LED3(Blue)

两个按键 BUTTON1 BUTTON2

LCD显示屏ST7735S (SPI3)

SI24R1 2.4G无线模块 (SPI1)

### 基本设计指标

板载传感器以及常用外接传感器驱动以及接口(UART I2C SPI)

8通道PWM输出，支持独立驱动4个H桥(正向 反向 刹车 开路)

USB VCP调试硬件支持

LCD显示状态信息，LCD背光支持PWM调节

板载5V DCDC降压模块

电压电流检测功能

支持采集外部电压

用户交互LED以及按键

CRSF接收机支持 GPS接收机支持

