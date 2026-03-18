/*********************************************************************************************************************
* TC264 Opensourec Library 即（TC264 开源库）是一个基于官方 SDK 接口的第三方开源库
* Copyright (c) 2022 SEEKFREE 逐飞科技
*
* 本文件是 TC264 开源库的一部分
*
* TC264 开源库 是免费软件
* 您可以根据自由软件基金会发布的 GPL（GNU General Public License，即 GNU通用公共许可证）的条款
* 即 GPL 的第3版（即 GPL3.0）或（您选择的）任何后来的版本，重新发布和/或修改它
*
* 本开源库的发布是希望它能发挥作用，但并未对其作任何的保证
* 甚至没有隐含的适销性或适合特定用途的保证
* 更多细节请参见 GPL
*
* 您应该在收到本开源库的同时收到一份 GPL 的副本
* 如果没有，请参阅<https://www.gnu.org/licenses/>
*
* 额外注明：
* 本开源库使用 GPL3.0 开源许可证协议 以上许可申明为译文版本
* 许可申明英文版在 able libraries/doc 文件夹下的 GPL3_permission_statement.txt 文件中
* 许可证副本在 able able libraries 文件夹下 able 子文件夹下的 LICENSE 文件
* 欢迎各位使用并传播本程序 但修改内容时必须保留逐飞科技的版权声明（即本声明）
*
* 文件名称          zf_device_ips130
* 公司名称          成都逐飞科技有限公司
* 版本信息          查看 able libraries/doc 文件夹下 able version 文件 版本说明
* 开发环境          ADS v1.10.2
* 适用平台          TC264D
* 店铺链接          https://seekfree.taobao.com/
*
* 修改记录
* 日期              作者                备注
* 2026-03-10       user               first version  基于 zf_device_ips114 适配 1.3寸 240x240 IPS屏
********************************************************************************************************************/
/********************************************************************************************************************
* 接线定义：
*                  ------------------------------------
*                  模块管脚              单片机管脚
*                  SCL                 查看 zf_device_ips130.h 中 IPS130_SCL_PIN 宏定义
*                  SDA                 查看 zf_device_ips130.h 中 IPS130_SDA_PIN 宏定义
*                  RST                 查看 zf_device_ips130.h 中 IPS130_RST_PIN 宏定义
*                  DC                  查看 zf_device_ips130.h 中 IPS130_DC_PIN 宏定义
*                  CS                  查看 zf_device_ips130.h 中 IPS130_CS_PIN 宏定义
*                  BLK                 查看 zf_device_ips130.h 中 IPS130_BLK_PIN 宏定义
*                  VCC                 3.3V电源
*                  GND                 电源地
*                  分辨率 240 * 240
*                  驱动IC ST7789
*                  ------------------------------------
********************************************************************************************************************/

#ifndef _zf_device_ips130_h_
#define _zf_device_ips130_h_

#include "zf_common_typedef.h"

//=================================================定义 IPS130 基本配置================================================
#define IPS130_USE_SOFT_SPI             (0)                                     // 默认使用硬件 SPI 方式驱动 当修改为 1 时 使用软件 SPI 方式驱动
#if IPS130_USE_SOFT_SPI                                                         // 这两行 颜色不对的不要管 颜色灰的就是没有用到
//====================================================软件 SPI 引脚==================================================
#define IPS130_SOFT_SPI_DELAY           (0 )                                    // 软件 SPI 的时钟延时周期 数值越小 SPI 通信速率越快
#define IPS130_SCL_PIN                  (P15_3)                                 // 软件 SPI SCK 引脚
#define IPS130_SDA_PIN                  (P15_5)                                 // 软件 SPI MOSI 引脚
//====================================================软件 SPI 引脚==================================================
#else
//====================================================硬件 SPI 引脚==================================================
#define IPS130_SPI_SPEED                (60*1000*1000)                          // 硬件 SPI 速率
#define IPS130_SPI                      (SPI_2)                                 // 硬件 SPI 号
#define IPS130_SCL_PIN                  (SPI2_SCLK_P15_3)                       // 硬件 SPI SCK 引脚
#define IPS130_SDA_PIN                  (SPI2_MOSI_P15_5)                       // 硬件 SPI MOSI 引脚
#define IPS130_SDA_IN_PIN               (SPI2_MISO_P15_4)                       // 定义SPI_MISO引脚  IPS没有MISO引脚，但是硬件的SPI然后要定义，在spi的初始化时会使用
//====================================================硬件 SPI 引脚==================================================
#endif

#define IPS130_RST_PIN                  (P15_1)                                  // 液晶复位引脚定义
#define IPS130_DC_PIN                   (P15_0)                                  // 液晶命令位引脚定义
#define IPS130_CS_PIN                   (P15_2)                                  // CS 片选引脚
#define IPS130_BLK_PIN                  (P15_4)                                  // 液晶背光引脚定义

#define IPS130_DEFAULT_DISPLAY_DIR      (IPS130_PORTAIT)                         // 默认的显示方向
#define IPS130_DEFAULT_PENCOLOR         (RGB565_RED)                             // 默认的画笔颜色
#define IPS130_DEFAULT_BGCOLOR          (RGB565_WHITE)                           // 默认的背景颜色
#define IPS130_DEFAULT_DISPLAY_FONT     (IPS130_8X16_FONT)                       // 默认的字体模式

#define IPS130_DC(x)                    ((x) ? (gpio_high(IPS130_DC_PIN))  : (gpio_low(IPS130_DC_PIN)))
#define IPS130_RST(x)                   ((x) ? (gpio_high(IPS130_RST_PIN)) : (gpio_low(IPS130_RST_PIN)))
#define IPS130_CS(x)                    ((x) ? (gpio_high(IPS130_CS_PIN))  : (gpio_low(IPS130_CS_PIN)))
#define IPS130_BLK(x)                   ((x) ? (gpio_high(IPS130_BLK_PIN)) : (gpio_low(IPS130_BLK_PIN)))
//=================================================定义 IPS130 基本配置================================================


//=================================================定义 IPS130 基本数据结构===============================================
typedef enum
{
    IPS130_PORTAIT                      = 0,                                     // 竖屏模式
    IPS130_PORTAIT_180                  = 1,                                     // 竖屏模式  旋转180
    IPS130_CROSSWISE                    = 2,                                     // 横屏模式
    IPS130_CROSSWISE_180                = 3,                                     // 横屏模式  旋转180
}ips130_dir_enum;

typedef enum
{
    IPS130_6X8_FONT                     = 0,                                     // 6x8      字体
    IPS130_8X16_FONT                    = 1,                                     // 8x16     字体
    IPS130_16X16_FONT                   = 2,                                     // 16x16    字体 目前不支持
}ips130_font_size_enum;

extern  uint16  ips130_width_max ;
extern  uint16  ips130_height_max;

//=================================================定义 IPS130 基本数据结构===============================================

//=================================================定义 IPS130 基本函数================================================
void    ips130_clear                    (void);
void    ips130_full                     (const uint16 color);
void    ips130_set_dir                  (ips130_dir_enum dir);
void    ips130_set_font                 (ips130_font_size_enum font);
void    ips130_set_color                (const uint16 pen, const  uint16 bgcolor);
void    ips130_draw_point               (uint16 x, uint16 y, const uint16 color);
void    ips130_draw_line                (uint16 x_start, uint16 y_start, uint16 x_end, uint16 y_end, const uint16 color);

void    ips130_show_char                (uint16 x, uint16 y, const char dat);
void    ips130_show_string              (uint16 x, uint16 y, const char dat[]);
void    ips130_show_int                 (uint16 x,uint16 y, const int32 dat, uint8 num);
void    ips130_show_uint                (uint16 x,uint16 y, const uint32 dat, uint8 num);
void    ips130_show_float               (uint16 x,uint16 y, const double dat, uint8 num, uint8 pointnum);

void    ips130_show_binary_image        (uint16 x, uint16 y, const uint8 *image, uint16 width, uint16 height, uint16 dis_width, uint16 dis_height);
void    ips130_show_gray_image          (uint16 x, uint16 y, const uint8 *image, uint16 width, uint16 height, uint16 dis_width, uint16 dis_height, uint8 threshold);
void    ips130_show_rgb565_image        (uint16 x, uint16 y, const uint16 *image, uint16 width, uint16 height, uint16 dis_width, uint16 dis_height, uint8 color_mode);

void    ips130_show_wave                (uint16 x, uint16 y, const uint16 *wave, uint16 width, uint16 value_max, uint16 dis_width, uint16 dis_value_max);
void    ips130_show_chinese             (uint16 x, uint16 y, uint8 size, const uint8 *chinese_buffer, uint8 number, const uint16 color);
void    ips130_init                     (void);
//=================================================定义 IPS130 基本函数================================================


//=================================================定义 IPS130 扩展函数================================================
#define ips130_displayimage7725(p, width, height)       (ips130_show_binary_image(0, 0, (p), OV7725_W, OV7725_H, (width), (height)))
#define ips130_displayimage03x(p, width, height)        (ips130_show_gray_image(0, 0, (p), MT9V03X_W, MT9V03X_H, (width), (height), 0))
#define ips130_displayimage8660(p, width, height)       (ips130_show_rgb565_image(0, 0, (p), SCC8660_W, SCC8660_H, (width), (height), 1))
//=================================================定义 IPS130 扩展函数================================================

#endif
