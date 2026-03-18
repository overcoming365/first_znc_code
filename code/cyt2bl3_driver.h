/*********************************************************************************************************************
* 文件名称          cyt2bl3_driver
* 备注              CYT2BL3 无刷双电机驱动板 UART通信驱动
*                   字节包协议：0xA5帧头 + 功能码 + 4字节数据 + 校验和
********************************************************************************************************************/

#ifndef _cyt2bl3_driver_h_
#define _cyt2bl3_driver_h_

//===================================================硬件配置=========================================================
#define CYT2BL3_UART                (UART_3)
#define CYT2BL3_BAUD                (460800)
#define CYT2BL3_TX_PIN              (UART3_TX_P15_6)
#define CYT2BL3_RX_PIN              (UART3_RX_P15_7)

//===================================================协议定义=========================================================
#define CYT2BL3_FRAME_HEAD          (0xA5)
#define CYT2BL3_FRAME_LEN          (7)             // 帧长度：帧头+功能码+4数据+校验

#define CYT2BL3_CMD_SET_DUTY        (0x01)          // 设置占空比
#define CYT2BL3_CMD_GET_SPEED       (0x02)          // 获取速度

#define CYT2BL3_DUTY_MAX            (10000)
#define CYT2BL3_DUTY_MIN            (-10000)

//===================================================全局变量=========================================================
extern int16 cyt2bl3_speed_left;                    // 左电机实际速度（CYT2BL3返回）
extern int16 cyt2bl3_speed_right;                   // 右电机实际速度（CYT2BL3返回）
extern uint8 cyt2bl3_speed_update_flag;             // 速度数据更新标志

//===================================================函数声明=========================================================
void  cyt2bl3_init(void);                                   // 初始化UART通信
void  cyt2bl3_set_duty(int16 left_duty, int16 right_duty);  // 设置左右电机占空比
void  cyt2bl3_request_speed(void);                          // 请求速度反馈
void  cyt2bl3_rx_callback(void);                            // UART RX中断回调

#endif
