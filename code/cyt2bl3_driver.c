/*********************************************************************************************************************
* 文件名称          cyt2bl3_driver
* 备注              CYT2BL3 无刷双电机驱动板 UART通信驱动
********************************************************************************************************************/

#include "zf_common_headfile.h"
#include "cyt2bl3_driver.h"

int16 cyt2bl3_speed_left  = 0;
int16 cyt2bl3_speed_right = 0;
uint8 cyt2bl3_speed_update_flag = 0;

static uint8 rx_buffer[CYT2BL3_FRAME_LEN];
static uint8 rx_index = 0;
static uint8 rx_state = 0;                          // 0:等待帧头 1:接收数据

//-------------------------------------------------------------------------------------------------------------------
// 函数简介      发送字节包帧
// 参数说明      cmd     功能码
// 参数说明      data1   左电机数据 (int16, big-endian)
// 参数说明      data2   右电机数据 (int16, big-endian)
//-------------------------------------------------------------------------------------------------------------------
static void cyt2bl3_send_frame(uint8 cmd, int16 data1, int16 data2)
{
    uint8 frame[CYT2BL3_FRAME_LEN];
    uint8 checksum = 0;

    frame[0] = CYT2BL3_FRAME_HEAD;
    frame[1] = cmd;
    frame[2] = (uint8)((uint16)data1 >> 8);
    frame[3] = (uint8)((uint16)data1 & 0xFF);
    frame[4] = (uint8)((uint16)data2 >> 8);
    frame[5] = (uint8)((uint16)data2 & 0xFF);

    for(uint8 i = 0; i < 6; i++)
    {
        checksum += frame[i];
    }
    frame[6] = checksum;

    uart_write_buffer(CYT2BL3_UART, frame, CYT2BL3_FRAME_LEN);
}

//-------------------------------------------------------------------------------------------------------------------
// 函数简介      初始化CYT2BL3通信
//-------------------------------------------------------------------------------------------------------------------
void cyt2bl3_init(void)
{
    uart_init(CYT2BL3_UART, CYT2BL3_BAUD, CYT2BL3_TX_PIN, CYT2BL3_RX_PIN);
    rx_index = 0;
    rx_state = 0;
}

//-------------------------------------------------------------------------------------------------------------------
// 函数简介      设置左右电机占空比
// 参数说明      left_duty   左电机占空比 (-10000 ~ 10000)
// 参数说明      right_duty  右电机占空比 (-10000 ~ 10000)
//-------------------------------------------------------------------------------------------------------------------
void cyt2bl3_set_duty(int16 left_duty, int16 right_duty)
{
    // 限幅
    if(left_duty > CYT2BL3_DUTY_MAX)   left_duty  = CYT2BL3_DUTY_MAX;
    if(left_duty < CYT2BL3_DUTY_MIN)   left_duty  = CYT2BL3_DUTY_MIN;
    if(right_duty > CYT2BL3_DUTY_MAX)  right_duty = CYT2BL3_DUTY_MAX;
    if(right_duty < CYT2BL3_DUTY_MIN)  right_duty = CYT2BL3_DUTY_MIN;

    cyt2bl3_send_frame(CYT2BL3_CMD_SET_DUTY, left_duty, right_duty);

    // TODO: 电机测试通过后再打开速度反馈请求
    // cyt2bl3_send_frame(CYT2BL3_CMD_GET_SPEED, 0, 0);
}

//-------------------------------------------------------------------------------------------------------------------
// 函数简介      单独请求CYT2BL3返回速度数据（一般不需要单独调用，set_duty已自带）
//-------------------------------------------------------------------------------------------------------------------
void cyt2bl3_request_speed(void)
{
    cyt2bl3_send_frame(CYT2BL3_CMD_GET_SPEED, 0, 0);
}

//-------------------------------------------------------------------------------------------------------------------
// 函数简介      UART3 RX中断回调 — 解析CYT2BL3返回的字节包
// 备注信息      在 isr.c 的 uart3_rx_isr 中调用
//-------------------------------------------------------------------------------------------------------------------
void cyt2bl3_rx_callback(void)
{
    uint8 data;

    // 逐字节从UART FIFO读取
    while(uart_query_byte(CYT2BL3_UART, &data))
    {
        switch(rx_state)
        {
            case 0:     // 等待帧头
                if(data == CYT2BL3_FRAME_HEAD)
                {
                    rx_buffer[0] = data;
                    rx_index = 1;
                    rx_state = 1;
                }
                break;

            case 1:     // 接收剩余字节
                rx_buffer[rx_index++] = data;
                if(rx_index >= CYT2BL3_FRAME_LEN)
                {
                    // 校验和验证
                    uint8 checksum = 0;
                    for(uint8 i = 0; i < 6; i++)
                    {
                        checksum += rx_buffer[i];
                    }

                    if(checksum == rx_buffer[6])
                    {
                        // 解析功能码
                        if(rx_buffer[1] == CYT2BL3_CMD_GET_SPEED)
                        {
                            cyt2bl3_speed_left  = (int16)((rx_buffer[2] << 8) | rx_buffer[3]);
                            cyt2bl3_speed_right = (int16)((rx_buffer[4] << 8) | rx_buffer[5]);
                            cyt2bl3_speed_update_flag = 1;
                        }
                    }

                    rx_state = 0;
                    rx_index = 0;
                }
                break;

            default:
                rx_state = 0;
                rx_index = 0;
                break;
        }
    }
}
