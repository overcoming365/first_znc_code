/*********************************************************************************************************************
* 文件名称          peripheral_init
* 备注              26届智能车主板外设初始化  根据原理图 Schematic3 V1.0 引脚映射
*
* 修改记录
* 日期              作者                备注
* 2026-03-10       user               first version
********************************************************************************************************************/

#include "zf_common_headfile.h"
#include "peripheral_init.h"
#include "cyt2bl3_driver.h"
#include "gyro_angle.h"
#include "node_detect.h"

//-------------------------------------------------------------------------------------------------------------------
// 函数简介      主板外设初始化
// 参数说明      void
// 返回参数      void
// 备注信息      在 cpu0_main 的 clock_init 和 debug_init 之后调用
//-------------------------------------------------------------------------------------------------------------------
void peripheral_init(void)
{
    // ==================== 蜂鸣器 GPIO 初始化 ====================
    // P02_7 → Q2 S8050 NPN三极管驱动蜂鸣器, 低电平关闭
    gpio_init(BUZZER_PIN, GPO, GPIO_LOW, GPO_PUSH_PULL);

    // ==================== IMU660RB 六轴陀螺仪 (SPI0) ====================
    // SPC=P20_11, SDI=P20_14, SDO=P20_12, CS=P20_13
    // 引脚配置在 zf_device_imu660rb.h 中已与原理图一致
    imu660rb_init();

    // ==================== 2.0寸 IPS 调参屏 (SPI2) ====================
    // BTB1: SCL=P15_3, SDA=P15_5, DC=P15_0, RST=P15_1, CS=P15_2, BLK=P15_4
    // IPS200 与 IPS130 引脚完全一致，直接替换
    ips200_init(IPS200_TYPE_SPI);
    ips200_set_dir(IPS200_PORTAIT);             // 竖屏 240x320

    // ==================== 摄像头 MT9V03X (UART1 + 8bit并行) ====================
    // U3: DATA=P00_0~P00_7, PCLK=P02_1(ERU_CH2), VSYNC=P02_0(ERU_CH3)
    //     UART_TX=P02_2, UART_RX=P02_3
    // 引脚配置在 zf_device_mt9v03x.h 中已与原理图一致
    mt9v03x_init();

    // ==================== 无线串口模块 (UART2) ====================
    // U6: TX=P10_5, RX=P10_6, RTS=P10_2
    // 引脚配置在 zf_device_wireless_uart.h 中已与原理图一致
    wireless_uart_init();

    // ==================== CYT2BL3 无刷驱动板 (UART3) ====================
    // 字节包协议，波特率460800
    cyt2bl3_init();

    // ==================== 逐飞助手初始化（无线串口通道）====================
    // 通过无线串口发送摄像头图像和示波器数据到PC端逐飞助手上位机
    seekfree_assistant_interface_init(SEEKFREE_ASSISTANT_WIRELESS_UART);
    seekfree_assistant_camera_information_config(
        SEEKFREE_ASSISTANT_MT9V03X,
        mt9v03x_image[0],
        MT9V03X_W, MT9V03X_H
    );

    // ==================== 陀螺仪零漂校准 ====================
    // 采样1000次取均值，需保持车体静止约1秒
    ips200_show_string(0, 0, "Gyro Calibrating...");
    gyro_offset_init();
    ips200_show_string(0, 0, "Gyro Ready!        ");
    system_delay_ms(500);

    // ==================== 节点检测初始化 ====================
    node_init();

    // ==================== 定时中断初始化 ====================
    pit_init(CCU60_CH0, 5000);      // 5ms定时：陀螺仪读取+角度积分
    pit_init(CCU60_CH1, 10000);     // 10ms定时：图像处理+控制输出
}
