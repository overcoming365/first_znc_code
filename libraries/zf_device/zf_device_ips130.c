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
* 2026-03-10       user               first version  基于 zf_device_ips114 适配 1.3寸 240x240 ST7789 IPS屏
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

#include "zf_common_debug.h"
#include "zf_common_font.h"
#include "zf_common_function.h"
#include "zf_driver_delay.h"
#include "zf_driver_soft_spi.h"
#include "zf_driver_spi.h"
#include "zf_device_ips130.h"

        uint16                  ips130_width_max    = 240;
        uint16                  ips130_height_max   = 240;
static uint16                   ips130_pencolor     = IPS130_DEFAULT_PENCOLOR;
static uint16                   ips130_bgcolor      = IPS130_DEFAULT_BGCOLOR;

static ips130_dir_enum          ips130_display_dir  = IPS130_DEFAULT_DISPLAY_DIR;
static ips130_font_size_enum    ips130_display_font = IPS130_DEFAULT_DISPLAY_FONT;

#if IPS130_USE_SOFT_SPI
static soft_spi_info_struct             ips130_spi;
#define ips130_write_8bit_data(data)                (soft_spi_write_8bit(&ips130_spi, (data)))
#define ips130_write_8bit_data_array(data, len)     (soft_spi_write_8bit_array(&ips130_spi, (data), (len)))
#define ips130_write_16bit_data(data)               (soft_spi_write_16bit(&ips130_spi, (data)))
#define ips130_write_16bit_data_array(data, len)    (soft_spi_write_16bit_array(&ips130_spi, (data), (len)))
#else
#define ips130_write_8bit_data(data)                (spi_write_8bit(IPS130_SPI, (data)))
#define ips130_write_8bit_data_array(data, len)     (spi_write_8bit_array(IPS130_SPI, (data), (len)))
#define ips130_write_16bit_data(data)               (spi_write_16bit(IPS130_SPI, (data)))
#define ips130_write_16bit_data_array(data, len)    (spi_write_16bit_array(IPS130_SPI, (data), (len)))
#endif

//-------------------------------------------------------------------------------------------------------------------
// 函数简介     写命令
//-------------------------------------------------------------------------------------------------------------------
static void ips130_write_index (const uint8 dat)
{
    IPS130_DC(0);
    ips130_write_8bit_data(dat);
    IPS130_DC(1);
}

//-------------------------------------------------------------------------------------------------------------------
// 函数简介     设置显示区域  240x240 方屏无偏移(竖屏) 旋转180度时行偏移80
//-------------------------------------------------------------------------------------------------------------------
static void ips130_set_region (const uint16 x1, const uint16 y1, const uint16 x2, const uint16 y2)
{
    zf_assert(x1 < ips130_width_max);
    zf_assert(y1 < ips130_height_max);
    zf_assert(x2 < ips130_width_max);
    zf_assert(y2 < ips130_height_max);

    switch(ips130_display_dir)
    {
        case IPS130_PORTAIT:
        {
            ips130_write_index(0x2a);
            ips130_write_16bit_data(x1);
            ips130_write_16bit_data(x2);
            ips130_write_index(0x2b);
            ips130_write_16bit_data(y1);
            ips130_write_16bit_data(y2);
            ips130_write_index(0x2c);
        }break;
        case IPS130_PORTAIT_180:
        {
            ips130_write_index(0x2a);
            ips130_write_16bit_data(x1);
            ips130_write_16bit_data(x2);
            ips130_write_index(0x2b);
            ips130_write_16bit_data(y1 + 80);
            ips130_write_16bit_data(y2 + 80);
            ips130_write_index(0x2c);
        }break;
        case IPS130_CROSSWISE:
        {
            ips130_write_index(0x2a);
            ips130_write_16bit_data(x1);
            ips130_write_16bit_data(x2);
            ips130_write_index(0x2b);
            ips130_write_16bit_data(y1);
            ips130_write_16bit_data(y2);
            ips130_write_index(0x2c);
        }break;
        case IPS130_CROSSWISE_180:
        {
            ips130_write_index(0x2a);
            ips130_write_16bit_data(x1 + 80);
            ips130_write_16bit_data(x2 + 80);
            ips130_write_index(0x2b);
            ips130_write_16bit_data(y1);
            ips130_write_16bit_data(y2);
            ips130_write_index(0x2c);
        }break;
    }
}

//-------------------------------------------------------------------------------------------------------------------
// 函数简介     IPS130 DEBUG初始化
//-------------------------------------------------------------------------------------------------------------------
static void ips130_debug_init (void)
{
    debug_output_struct info;
    debug_output_struct_init(&info);

    info.type_index = 1;
    info.display_x_max = ips130_width_max;
    info.display_y_max = ips130_height_max;

    switch(ips130_display_font)
    {
        case IPS130_6X8_FONT:
        {
            info.font_x_size = 6;
            info.font_y_size = 8;
        }break;
        case IPS130_8X16_FONT:
        {
            info.font_x_size = 8;
            info.font_y_size = 16;
        }break;
        case IPS130_16X16_FONT:
        {
            // 暂不支持
        }break;
    }
    info.output_screen = ips130_show_string;
    info.output_screen_clear = ips130_clear;

    debug_output_init(&info);
}

//-------------------------------------------------------------------------------------------------------------------
// 函数简介     IPS130 清屏函数
//-------------------------------------------------------------------------------------------------------------------
void ips130_clear (void)
{
    uint16 color_buffer[ips130_width_max];
    uint32 i = 0, j = 0;

    IPS130_CS(0);
    ips130_set_region(0, 0, ips130_width_max - 1, ips130_height_max - 1);
    for(i = 0; i < ips130_width_max; i ++)
    {
        color_buffer[i] = ips130_bgcolor;
    }
    for (j = 0; j < ips130_height_max; j ++)
    {
        ips130_write_16bit_data_array(color_buffer, ips130_width_max);
    }
    IPS130_CS(1);
}

//-------------------------------------------------------------------------------------------------------------------
// 函数简介     IPS130 屏幕填充函数
//-------------------------------------------------------------------------------------------------------------------
void ips130_full (const uint16 color)
{
    uint16 color_buffer[ips130_width_max];
    uint32 i = 0, j = 0;

    IPS130_CS(0);
    ips130_set_region(0, 0, ips130_width_max - 1, ips130_height_max - 1);
    for(i = 0; i < ips130_width_max; i ++)
    {
        color_buffer[i] = color;
    }
    for (j = 0; j < ips130_height_max; j ++)
    {
        ips130_write_16bit_data_array(color_buffer, ips130_width_max);
    }
    IPS130_CS(1);
}

//-------------------------------------------------------------------------------------------------------------------
// 函数简介     设置显示方向  240x240方屏 宽高始终为240
//-------------------------------------------------------------------------------------------------------------------
void ips130_set_dir (ips130_dir_enum dir)
{
    ips130_display_dir = dir;
    ips130_width_max = 240;
    ips130_height_max = 240;
}

//-------------------------------------------------------------------------------------------------------------------
// 函数简介     设置显示字体
//-------------------------------------------------------------------------------------------------------------------
void ips130_set_font (ips130_font_size_enum font)
{
    ips130_display_font = font;
}

//-------------------------------------------------------------------------------------------------------------------
// 函数简介     设置显示颜色
//-------------------------------------------------------------------------------------------------------------------
void ips130_set_color (const uint16 pen, const uint16 bgcolor)
{
    ips130_pencolor = pen;
    ips130_bgcolor = bgcolor;
}

//-------------------------------------------------------------------------------------------------------------------
// 函数简介     IPS130 画点
//-------------------------------------------------------------------------------------------------------------------
void ips130_draw_point (uint16 x, uint16 y, const uint16 color)
{
    zf_assert(x < ips130_width_max);
    zf_assert(y < ips130_height_max);

    IPS130_CS(0);
    ips130_set_region(x, y, x, y);
    ips130_write_16bit_data(color);
    IPS130_CS(1);
}

//-------------------------------------------------------------------------------------------------------------------
// 函数简介     IPS130 画线
//-------------------------------------------------------------------------------------------------------------------
void ips130_draw_line (uint16 x_start, uint16 y_start, uint16 x_end, uint16 y_end, const uint16 color)
{
    zf_assert(x_start < ips130_width_max);
    zf_assert(y_start < ips130_height_max);
    zf_assert(x_end < ips130_width_max);
    zf_assert(y_end < ips130_height_max);

    int16 x_dir = (x_start < x_end ? 1 : -1);
    int16 y_dir = (y_start < y_end ? 1 : -1);
    float temp_rate = 0;
    float temp_b = 0;

    do
    {
        if(x_start != x_end)
        {
            temp_rate = (float)(y_start - y_end) / (float)(x_start - x_end);
            temp_b = (float)y_start - (float)x_start * temp_rate;
        }
        else
        {
            while(y_start != y_end)
            {
                ips130_draw_point(x_start, y_start, color);
                y_start += y_dir;
            }
            ips130_draw_point(x_start, y_start, color);
            break;
        }
        if(func_abs(y_start - y_end) > func_abs(x_start - x_end))
        {
            while(y_start != y_end)
            {
                ips130_draw_point(x_start, y_start, color);
                y_start += y_dir;
                x_start = (int16)(((float)y_start - temp_b) / temp_rate);
            }
            ips130_draw_point(x_start, y_start, color);
        }
        else
        {
            while(x_start != x_end)
            {
                ips130_draw_point(x_start, y_start, color);
                x_start += x_dir;
                y_start = (int16)((float)x_start * temp_rate + temp_b);
            }
            ips130_draw_point(x_start, y_start, color);
        }
    }while(0);
}

//-------------------------------------------------------------------------------------------------------------------
// 函数简介     IPS130 显示字符
//-------------------------------------------------------------------------------------------------------------------
void ips130_show_char (uint16 x, uint16 y, const char dat)
{
    zf_assert(x < ips130_width_max);
    zf_assert(y < ips130_height_max);

    uint8 i = 0, j = 0;

    IPS130_CS(0);
    switch(ips130_display_font)
    {
        case IPS130_6X8_FONT:
        {
            uint16 display_buffer[6*8];
            ips130_set_region(x, y, x + 5, y + 7);
            for(i = 0; 6 > i; i ++)
            {
                uint8 temp_top = ascii_font_6x8[dat - 32][i];
                for(j = 0; 8 > j; j ++)
                {
                    if(temp_top & 0x01)
                    {
                        display_buffer[i + j * 6] = (ips130_pencolor);
                    }
                    else
                    {
                        display_buffer[i + j * 6] = (ips130_bgcolor);
                    }
                    temp_top >>= 1;
                }
            }
            ips130_write_16bit_data_array(display_buffer, 6*8);
        }break;
        case IPS130_8X16_FONT:
        {
            uint16 display_buffer[8*16];
            ips130_set_region(x, y, x + 7, y + 15);
            for(i = 0; 8 > i; i ++)
            {
                uint8 temp_top = ascii_font_8x16[dat - 32][i];
                uint8 temp_bottom = ascii_font_8x16[dat - 32][i + 8];
                for(j = 0; 8 > j; j ++)
                {
                    if(temp_top & 0x01)
                    {
                        display_buffer[i + j * 8] = (ips130_pencolor);
                    }
                    else
                    {
                        display_buffer[i + j * 8] = (ips130_bgcolor);
                    }
                    temp_top >>= 1;
                }
                for(j = 0; 8 > j; j ++)
                {
                    if(temp_bottom & 0x01)
                    {
                        display_buffer[i + j * 8 + 4 * 16] = (ips130_pencolor);
                    }
                    else
                    {
                        display_buffer[i + j * 8 + 4 * 16] = (ips130_bgcolor);
                    }
                    temp_bottom >>= 1;
                }
            }
            ips130_write_16bit_data_array(display_buffer, 8 * 16);
        }break;
        case IPS130_16X16_FONT:
        {
            // 暂不支持
        }break;
    }
    IPS130_CS(1);
}

//-------------------------------------------------------------------------------------------------------------------
// 函数简介     IPS130 显示字符串
//-------------------------------------------------------------------------------------------------------------------
void ips130_show_string (uint16 x, uint16 y, const char dat[])
{
    zf_assert(x < ips130_width_max);
    zf_assert(y < ips130_height_max);

    uint16 j = 0;
    while('\0' != dat[j])
    {
        switch(ips130_display_font)
        {
            case IPS130_6X8_FONT:   ips130_show_char(x + 6 * j, y, dat[j]); break;
            case IPS130_8X16_FONT:  ips130_show_char(x + 8 * j, y, dat[j]); break;
            case IPS130_16X16_FONT: break;
        }
        j ++;
    }
}

//-------------------------------------------------------------------------------------------------------------------
// 函数简介     IPS130 显示32位有符号数
//-------------------------------------------------------------------------------------------------------------------
void ips130_show_int (uint16 x, uint16 y, const int32 dat, uint8 num)
{
    zf_assert(x < ips130_width_max);
    zf_assert(y < ips130_height_max);
    zf_assert(0 < num);
    zf_assert(10 >= num);

    int32 dat_temp = dat;
    int32 offset = 1;
    char data_buffer[12];

    memset(data_buffer, 0, 12);
    memset(data_buffer, ' ', num + 1);

    if(10 > num)
    {
        for(; 0 < num; num --)
        {
            offset *= 10;
        }
        dat_temp %= offset;
    }
    func_int_to_str(data_buffer, dat_temp);
    ips130_show_string(x, y, (const char *)&data_buffer);
}

//-------------------------------------------------------------------------------------------------------------------
// 函数简介     IPS130 显示32位无符号数
//-------------------------------------------------------------------------------------------------------------------
void ips130_show_uint (uint16 x, uint16 y, const uint32 dat, uint8 num)
{
    zf_assert(x < ips130_width_max);
    zf_assert(y < ips130_height_max);
    zf_assert(0 < num);
    zf_assert(10 >= num);

    uint32 dat_temp = dat;
    int32 offset = 1;
    char data_buffer[12];
    memset(data_buffer, 0, 12);
    memset(data_buffer, ' ', num);

    if(10 > num)
    {
        for(; 0 < num; num --)
        {
            offset *= 10;
        }
        dat_temp %= offset;
    }
    func_uint_to_str(data_buffer, dat_temp);
    ips130_show_string(x, y, (const char *)&data_buffer);
}

//-------------------------------------------------------------------------------------------------------------------
// 函数简介     IPS130 显示浮点数
//-------------------------------------------------------------------------------------------------------------------
void ips130_show_float (uint16 x, uint16 y, const double dat, uint8 num, uint8 pointnum)
{
    zf_assert(x < ips130_width_max);
    zf_assert(y < ips130_height_max);
    zf_assert(0 < num);
    zf_assert(8 >= num);
    zf_assert(0 < pointnum);
    zf_assert(6 >= pointnum);

    double dat_temp = dat;
    double offset = 1.0;
    char data_buffer[17];
    memset(data_buffer, 0, 17);
    memset(data_buffer, ' ', num + pointnum + 2);

    for(; 0 < num; num --)
    {
        offset *= 10;
    }
    dat_temp = dat_temp - ((int)dat_temp / (int)offset) * offset;
    func_double_to_str(data_buffer, dat_temp, pointnum);
    ips130_show_string(x, y, data_buffer);
}

//-------------------------------------------------------------------------------------------------------------------
// 函数简介     IPS130 显示二值图像
//-------------------------------------------------------------------------------------------------------------------
void ips130_show_binary_image (uint16 x, uint16 y, const uint8 *image, uint16 width, uint16 height, uint16 dis_width, uint16 dis_height)
{
    zf_assert(x < ips130_width_max);
    zf_assert(y < ips130_height_max);
    zf_assert(NULL != image);

    uint32 i = 0, j = 0;
    uint8 temp = 0;
    uint32 width_index = 0;
    uint16 data_buffer[dis_width];
    const uint8 *image_temp;

    IPS130_CS(0);
    ips130_set_region(x, y, x + dis_width - 1, y + dis_height - 1);

    for(j = 0; j < dis_height; j ++)
    {
        image_temp = image + j * height / dis_height * width / 8;
        for(i = 0; i < dis_width; i ++)
        {
            width_index = i * width / dis_width;
            temp = *(image_temp + width_index / 8);
            if(0x80 & (temp << (width_index % 8)))
            {
                data_buffer[i] = (RGB565_WHITE);
            }
            else
            {
                data_buffer[i] = (RGB565_BLACK);
            }
        }
        ips130_write_16bit_data_array(data_buffer, dis_width);
    }
    IPS130_CS(1);
}

//-------------------------------------------------------------------------------------------------------------------
// 函数简介     IPS130 显示 8bit 灰度图像 带阈值二值化
//-------------------------------------------------------------------------------------------------------------------
void ips130_show_gray_image (uint16 x, uint16 y, const uint8 *image, uint16 width, uint16 height, uint16 dis_width, uint16 dis_height, uint8 threshold)
{
    zf_assert(x < ips130_width_max);
    zf_assert(y < ips130_height_max);
    zf_assert(NULL != image);

    uint32 i = 0, j = 0;
    uint16 data_buffer[dis_width];
    const uint8 *image_temp;

    IPS130_CS(0);
    ips130_set_region(x, y, x + dis_width - 1, y + dis_height - 1);

    for(j = 0; j < dis_height; j ++)
    {
        image_temp = image + j * height / dis_height * width;
        for(i = 0; i < dis_width; i ++)
        {
            uint8 color = *(image_temp + i * width / dis_width);
            if(threshold == 0)
            {
                data_buffer[i] = ((color >> 3) << 11) | ((color >> 2) << 5) | (color >> 3);
            }
            else if(color > threshold)
            {
                data_buffer[i] = (RGB565_WHITE);
            }
            else
            {
                data_buffer[i] = (RGB565_BLACK);
            }
        }
        ips130_write_16bit_data_array(data_buffer, dis_width);
    }
    IPS130_CS(1);
}

//-------------------------------------------------------------------------------------------------------------------
// 函数简介     IPS130 显示 RGB565 彩色图像
//-------------------------------------------------------------------------------------------------------------------
void ips130_show_rgb565_image (uint16 x, uint16 y, const uint16 *image, uint16 width, uint16 height, uint16 dis_width, uint16 dis_height, uint8 color_mode)
{
    zf_assert(x < ips130_width_max);
    zf_assert(y < ips130_height_max);
    zf_assert(NULL != image);

    uint32 i = 0, j = 0;
    uint16 data_buffer[dis_width];
    const uint16 *image_temp;

    IPS130_CS(0);
    ips130_set_region(x, y, x + dis_width - 1, y + dis_height - 1);

    for(j = 0; j < dis_height; j ++)
    {
        image_temp = image + j * height / dis_height * width;
        for(i = 0; i < dis_width; i ++)
        {
            uint16 color = *(image_temp + i * width / dis_width);
            if(color_mode)
            {
                color = ((color & 0xff) << 8) | (color >> 8);
            }
            data_buffer[i] = color;
        }
        ips130_write_16bit_data_array(data_buffer, dis_width);
    }
    IPS130_CS(1);
}

//-------------------------------------------------------------------------------------------------------------------
// 函数简介     IPS130 显示波形
//-------------------------------------------------------------------------------------------------------------------
void ips130_show_wave (uint16 x, uint16 y, const uint16 *wave, uint16 width, uint16 value_max, uint16 dis_width, uint16 dis_value_max)
{
    zf_assert(x < ips130_width_max);
    zf_assert(y < ips130_height_max);
    zf_assert(NULL != wave);

    uint32 i = 0, j = 0;
    uint16 data_buffer[dis_width];

    IPS130_CS(0);
    ips130_set_region(x, y, x + dis_width - 1, y + dis_value_max - 1);

    for(j = 0; j < dis_value_max; j ++)
    {
        for(i = 0; i < dis_width; i ++)
        {
            uint32 value_temp = *(wave + i * width / dis_width);
            value_temp = value_temp * (dis_value_max - 1) / value_max;
            if((dis_value_max - 1) - j == value_temp)
            {
                data_buffer[i] = (ips130_pencolor);
            }
            else
            {
                data_buffer[i] = (ips130_bgcolor);
            }
        }
        ips130_write_16bit_data_array(data_buffer, dis_width);
    }
    IPS130_CS(1);
}

//-------------------------------------------------------------------------------------------------------------------
// 函数简介     IPS130 汉字显示
//-------------------------------------------------------------------------------------------------------------------
void ips130_show_chinese (uint16 x, uint16 y, uint8 size, const uint8 *chinese_buffer, uint8 number, const uint16 color)
{
    zf_assert(x < ips130_width_max);
    zf_assert(y < ips130_height_max);
    zf_assert(NULL != chinese_buffer);

    uint8 i, j, k;
    uint16 data_buffer[size * size];
    const uint8 *temp_chinese_buffer;

    IPS130_CS(0);
    for(k = 0; k < number; k ++)
    {
        ips130_set_region(x + size * k, y, x + size * (k + 1) - 1, y + size - 1);
        temp_chinese_buffer = chinese_buffer + k * size * size / 8;
        for(i = 0; i < size; i ++)
        {
            for(j = 0; j < size; j ++)
            {
                if((*temp_chinese_buffer >> (7 - j % 8)) & 0x01)
                {
                    data_buffer[j + i * size] = color;
                }
                else
                {
                    data_buffer[j + i * size] = ips130_bgcolor;
                }
                if(j % 8 == 7)
                {
                    temp_chinese_buffer ++;
                }
            }
        }
        ips130_write_16bit_data_array(data_buffer, size * size);
    }
    IPS130_CS(1);
}

//-------------------------------------------------------------------------------------------------------------------
// 函数简介     1.3寸 IPS液晶初始化  ST7789驱动  240x240分辨率
//-------------------------------------------------------------------------------------------------------------------
void ips130_init (void)
{
#if IPS130_USE_SOFT_SPI
    soft_spi_init(&ips130_spi, 0, IPS130_SOFT_SPI_DELAY, IPS130_SCL_PIN, IPS130_SDA_PIN, SOFT_SPI_PIN_NULL, SOFT_SPI_PIN_NULL);
#else
    spi_init(IPS130_SPI, SPI_MODE0, IPS130_SPI_SPEED, IPS130_SCL_PIN, IPS130_SDA_PIN, IPS130_SDA_IN_PIN, SPI_CS_NULL);
#endif

    gpio_init(IPS130_DC_PIN, GPO, GPIO_LOW, GPO_PUSH_PULL);
    gpio_init(IPS130_RST_PIN, GPO, GPIO_LOW, GPO_PUSH_PULL);
    gpio_init(IPS130_CS_PIN, GPO, GPIO_HIGH, GPO_PUSH_PULL);
    gpio_init(IPS130_BLK_PIN, GPO, GPIO_HIGH, GPO_PUSH_PULL);

    ips130_set_dir(ips130_display_dir);
    ips130_set_color(ips130_pencolor, ips130_bgcolor);

    IPS130_RST(0);
    system_delay_ms(5);

    IPS130_RST(1);
    system_delay_ms(120);

    IPS130_CS(0);

    ips130_write_index(0x11);                                                   // Sleep Out
    system_delay_ms(120);

    ips130_write_index(0x36);                                                   // MADCTL 显示方向控制
    switch(ips130_display_dir)
    {
        case IPS130_PORTAIT:        ips130_write_8bit_data(0x00);   break;      // 竖屏 正常
        case IPS130_PORTAIT_180:    ips130_write_8bit_data(0xC0);   break;      // 竖屏 旋转180
        case IPS130_CROSSWISE:      ips130_write_8bit_data(0x60);   break;      // 横屏 顺时针90
        case IPS130_CROSSWISE_180:  ips130_write_8bit_data(0xA0);   break;      // 横屏 逆时针90
    }

    ips130_write_index(0x3A);                                                   // 像素格式 RGB565
    ips130_write_8bit_data(0x05);

    ips130_write_index(0xB2);                                                   // Porch Setting
    ips130_write_8bit_data(0x0C);
    ips130_write_8bit_data(0x0C);
    ips130_write_8bit_data(0x00);
    ips130_write_8bit_data(0x33);
    ips130_write_8bit_data(0x33);

    ips130_write_index(0xB7);                                                   // Gate Control
    ips130_write_8bit_data(0x35);

    ips130_write_index(0xBB);                                                   // VCOM Setting
    ips130_write_8bit_data(0x37);

    ips130_write_index(0xC0);                                                   // LCM Control
    ips130_write_8bit_data(0x2C);

    ips130_write_index(0xC2);                                                   // VDV and VRH Command Enable
    ips130_write_8bit_data(0x01);

    ips130_write_index(0xC3);                                                   // VRH Set
    ips130_write_8bit_data(0x12);

    ips130_write_index(0xC4);                                                   // VDV Set
    ips130_write_8bit_data(0x20);

    ips130_write_index(0xC6);                                                   // Frame Rate Control
    ips130_write_8bit_data(0x0F);

    ips130_write_index(0xD0);                                                   // Power Control
    ips130_write_8bit_data(0xA4);
    ips130_write_8bit_data(0xA1);

    ips130_write_index(0xE0);                                                   // Positive Gamma
    ips130_write_8bit_data(0xD0);
    ips130_write_8bit_data(0x04);
    ips130_write_8bit_data(0x0D);
    ips130_write_8bit_data(0x11);
    ips130_write_8bit_data(0x13);
    ips130_write_8bit_data(0x2B);
    ips130_write_8bit_data(0x3F);
    ips130_write_8bit_data(0x54);
    ips130_write_8bit_data(0x4C);
    ips130_write_8bit_data(0x18);
    ips130_write_8bit_data(0x0D);
    ips130_write_8bit_data(0x0B);
    ips130_write_8bit_data(0x1F);
    ips130_write_8bit_data(0x23);

    ips130_write_index(0xE1);                                                   // Negative Gamma
    ips130_write_8bit_data(0xD0);
    ips130_write_8bit_data(0x04);
    ips130_write_8bit_data(0x0C);
    ips130_write_8bit_data(0x11);
    ips130_write_8bit_data(0x13);
    ips130_write_8bit_data(0x2C);
    ips130_write_8bit_data(0x3F);
    ips130_write_8bit_data(0x44);
    ips130_write_8bit_data(0x51);
    ips130_write_8bit_data(0x2F);
    ips130_write_8bit_data(0x1F);
    ips130_write_8bit_data(0x1F);
    ips130_write_8bit_data(0x20);
    ips130_write_8bit_data(0x23);

    ips130_write_index(0x21);                                                   // Display Inversion On
    ips130_write_index(0x29);                                                   // Display On

    IPS130_CS(1);

    ips130_debug_init();
    ips130_clear();
}
