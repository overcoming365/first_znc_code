# TC264 智能车项目

## 项目概述
26届智能车竞赛项目，基于英飞凌TC264D芯片 + 逐飞开源库 V3.4.1。
开发环境：AURIX Development Studio (ADS) v1.10.2, Tasking编译器。

## 硬件平台（主板原理图 Schematic3 V1.0）

### 核心板
- TC264核心板 (U1)，122引脚，双核 TriCore 架构

### 电源系统
- XT30 电池输入 → SL27517保护 → TPS54308 DC-DC(+5V) → A50B5 LDO(+3.3V)
- 摄像头独立 LDO 供电 (C_+3.3V)
- SS12D06 拨动电源开关

### 外设模块及引脚分配
| 模块 | 器件 | 接口方式 | 核心板引脚 |
|------|------|----------|-----------|
| 摄像头 | U3 2x8P排母 | 8位并行数据 | P00.0~P00.7(数据), P02.x(控制) |
| 陀螺仪 | U5 ICM20602 | SPI | SPC/SDI/SDO/CS(待代码确认具体引脚) |
| 蓝牙 | U6 | UART | TX/RX(P15.x组) |
| 调参屏 | BTB1 2x5P | SPI+IIC | P14.x/P15.x(DC/CS0/SCL/SDA/RST/INT/SDAM/SCLM) |
| 蜂鸣器 | U17 BEEP_SMT | GPIO | P02.7 → Q2(S8050) 驱动 |
| 串口1 | CN1 XH2.54-3P | UART1 | TX1/RX1 |
| 串口3 | CN2 XH2.54-3P | UART3 | TX3/RX3 |
| 指示灯 | LED1~LED4 | GPIO | 电源状态指示(VCC/+5V/+3.3V/C_+3.3V) |

## 代码架构（分层设计）

```
应用层 (code/)                    ← 用户代码
  ↓
组件层 (libraries/zf_components/) ← printf重定向、逐飞助手
  ↓
设备驱动层 (libraries/zf_device/) ← 31个高级设备驱动
  ↓
底层驱动层 (libraries/zf_driver/) ← 14个芯片外设驱动
  ↓
公共库层 (libraries/zf_common/)   ← 基础类型、时钟、FIFO、中断
  ↓
官方iLLD库 (libraries/infineon_libraries/) ← 英飞凌寄存器级驱动
  ↓
TC264硬件
```

## 关键目录
- `code/` - 用户应用代码（main.c等放在此处）
- `libraries/zf_driver/` - 底层驱动(GPIO/UART/SPI/PWM/ADC/PIT/Encoder/Flash/DMA/EXTI/Timer/Delay/SoftSPI/SoftIIC)
- `libraries/zf_device/` - 设备驱动(IMU/摄像头/屏幕/GPS/蓝牙/WiFi/编码器/测距等)
- `libraries/zf_common/` - 公共库(类型定义/时钟/调试/FIFO/字体/工具函数/中断)
- `libraries/zf_components/` - 应用组件(printf重定向/逐飞助手)
- `libraries/infineon_libraries/` - 英飞凌官方iLLD库

## 常用API速查

### GPIO
```c
gpio_init(P02_7, GPO_PUSH_PULL, GPIO_LOW, GPIO_FLOATING_IN);
gpio_high(P02_7); / gpio_low(P02_7); / gpio_toggle_level(P02_7);
uint8 val = gpio_get_level(P02_7);
```

### UART
```c
uart_init(UART_0, 115200, UART0_TX_P14_0, UART0_RX_P14_1);
uart_write_byte(UART_0, data);
uart_write_string(UART_0, "hello\r\n");
```

### PWM
```c
pwm_init(ATOM0_CH0_P00_0, 50, 0);   // 频率Hz, 初始占空比
pwm_set_duty(ATOM0_CH0_P00_0, 5000); // 占空比0~10000
```

### ADC
```c
adc_init(ADC0_CH0_A0, ADC_12BIT);
uint16 val = adc_convert(ADC0_CH0_A0);
uint16 avg = adc_mean_filter_convert(ADC0_CH0_A0, 10);
```

### PIT定时器
```c
pit_init(CCU60_CH0, 1000); // 1ms定时中断
```

### 编码器
```c
encoder_init(TIM2_ENCODER, TIM2_ENCODER_CH1_P33_7, TIM2_ENCODER_CH2_P33_6);
int16 count = encoder_get_count(TIM2_ENCODER);
encoder_clear_count(TIM2_ENCODER);
```

## 编码规范
- 头文件统一包含: `#include "zf_common_headfile.h"`
- 用户代码放在 `code/` 目录下
- 中断服务函数在 isr.c 中配置
- 引脚使用枚举常量(如 P02_7, UART0_TX_P14_0)
