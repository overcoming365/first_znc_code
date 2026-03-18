/*********************************************************************************************************************
* 文件名称          image_process
* 备注              摄像头图像处理
*                   参考逐飞演示车模浅析 2.1节：大津法二值化 + 边线搜索 + 中线偏差
********************************************************************************************************************/

#include "zf_common_headfile.h"
#include "image_process.h"

uint8  image_binary[IMG_H][IMG_W];
int16  left_edge[IMG_H];
int16  right_edge[IMG_H];
int16  center_line[IMG_H];
int16  image_error     = 0;
uint8  image_threshold = 128;

//-------------------------------------------------------------------------------------------------------------------
// 函数简介      分区大津法计算二值化阈值
// 返回参数      uint8   最佳阈值
// 备注信息      参考文章：统计灰度直方图，遍历阈值计算最大类间方差
//              分区策略：只统计中间区域，去除远处和边缘的背景干扰
//-------------------------------------------------------------------------------------------------------------------
uint8 image_otsu_threshold(void)
{
    uint32 histogram[256] = {0};
    uint32 total_pixels = 0;

    // 分区统计：只用中间区域的像素（去除过远和边缘干扰）
    // 行范围：30~110（避免太远和太近），列范围：20~168（避免边缘）
    for(uint8 row = 30; row < 110; row++)
    {
        for(uint8 col = 20; col < 168; col++)
        {
            histogram[mt9v03x_image[row][col]]++;
            total_pixels++;
        }
    }

    // 大津法：遍历阈值0~255，找最大类间方差
    uint32 sum_total = 0;
    for(uint16 i = 0; i < 256; i++)
    {
        sum_total += i * histogram[i];
    }

    uint32 sum_bg = 0;
    uint32 weight_bg = 0;
    float max_variance = 0.0f;
    uint8 best_threshold = 128;

    for(uint16 t = 0; t < 256; t++)
    {
        weight_bg += histogram[t];
        if(weight_bg == 0)
            continue;

        uint32 weight_fg = total_pixels - weight_bg;
        if(weight_fg == 0)
            break;

        sum_bg += t * histogram[t];

        float mean_bg = (float)sum_bg / (float)weight_bg;
        float mean_fg = (float)(sum_total - sum_bg) / (float)weight_fg;
        float diff = mean_bg - mean_fg;

        float variance = (float)weight_bg * (float)weight_fg * diff * diff;

        if(variance > max_variance)
        {
            max_variance = variance;
            best_threshold = (uint8)t;
        }
    }

    image_threshold = best_threshold;
    return best_threshold;
}

//-------------------------------------------------------------------------------------------------------------------
// 函数简介      图像二值化
// 参数说明      threshold   阈值
// 备注信息      大于阈值为白色(255)，小于等于为黑色(0)
//-------------------------------------------------------------------------------------------------------------------
void image_binarize(uint8 threshold)
{
    for(uint8 row = 0; row < IMG_H; row++)
    {
        for(uint8 col = 0; col < IMG_W; col++)
        {
            image_binary[row][col] = (mt9v03x_image[row][col] > threshold) ? 255 : 0;
        }
    }
}

//-------------------------------------------------------------------------------------------------------------------
// 函数简介      逐行搜索左右边线
// 备注信息      从图像底部（近处）往上（远处）逐行扫描
//              在每行中从中线位置向左搜索白→黑跳变（左边线）
//              从中线位置向右搜索白→黑跳变（右边线）
//              2cm引导线在蓝色背景上，白色为引导线，找引导线两侧边界
//-------------------------------------------------------------------------------------------------------------------
void image_find_edges(void)
{
    int16 last_center = IMG_CENTER;                 // 上一行的中线位置，用于引导搜索

    for(int16 row = EDGE_SEARCH_START_ROW; row >= EDGE_SEARCH_END_ROW; row--)
    {
        int16 left = EDGE_LOST_LEFT;
        int16 right = EDGE_LOST_RIGHT;

        // 从上一行中线向左搜索：找白→黑跳变（引导线左边界）
        for(int16 col = last_center; col >= 2; col--)
        {
            // 检测从白色(引导线)到黑色(背景)的跳变
            if(image_binary[row][col] == 255 && image_binary[row][col - 1] == 0)
            {
                left = col;
                break;
            }
            // 也检测从亮到暗的跳变（赛道边缘）
            if(image_binary[row][col] == 0 && image_binary[row][col - 1] == 0)
            {
                left = col;
                break;
            }
        }

        // 从上一行中线向右搜索：找白→黑跳变（引导线右边界）
        for(int16 col = last_center; col < IMG_W - 2; col++)
        {
            if(image_binary[row][col] == 255 && image_binary[row][col + 1] == 0)
            {
                right = col;
                break;
            }
            if(image_binary[row][col] == 0 && image_binary[row][col + 1] == 0)
            {
                right = col;
                break;
            }
        }

        left_edge[row]  = left;
        right_edge[row] = right;

        // 更新搜索起点为当前行中线
        last_center = (left + right) / 2;

        // 限幅防止搜索起点越界
        if(last_center < 5)
            last_center = 5;
        if(last_center > IMG_W - 5)
            last_center = IMG_W - 5;
    }

    // 底部未搜索的行，直接用默认值
    for(int16 row = IMG_H - 1; row > EDGE_SEARCH_START_ROW; row--)
    {
        left_edge[row]  = EDGE_LOST_LEFT;
        right_edge[row] = EDGE_LOST_RIGHT;
    }
    // 顶部未搜索的行
    for(int16 row = EDGE_SEARCH_END_ROW - 1; row >= 0; row--)
    {
        left_edge[row]  = left_edge[EDGE_SEARCH_END_ROW];
        right_edge[row] = right_edge[EDGE_SEARCH_END_ROW];
    }
}

//-------------------------------------------------------------------------------------------------------------------
// 函数简介      计算中线
// 备注信息      中线 = (左边线 + 右边线) / 2
//-------------------------------------------------------------------------------------------------------------------
void image_calc_centerline(void)
{
    for(int16 row = EDGE_SEARCH_END_ROW; row <= EDGE_SEARCH_START_ROW; row++)
    {
        center_line[row] = (left_edge[row] + right_edge[row]) / 2;
    }
}

//-------------------------------------------------------------------------------------------------------------------
// 函数简介      加权偏差计算
// 返回参数      int16   偏差值（正=偏右需左转，负=偏左需右转）
// 备注信息      近处行（底部）权重大，远处行权重小
//              这样车在弯道时更关注近处的偏差进行转向
//-------------------------------------------------------------------------------------------------------------------
int16 image_calc_error(void)
{
    int32 weighted_sum = 0;
    int32 weight_total = 0;

    // 从近处到远处，权重递减
    for(int16 row = EDGE_SEARCH_START_ROW; row >= EDGE_SEARCH_END_ROW; row--)
    {
        // 权重：近处大，远处小（线性递减）
        int16 weight = row - EDGE_SEARCH_END_ROW + 1;

        int16 deviation = center_line[row] - IMG_CENTER;
        weighted_sum += deviation * weight;
        weight_total += weight;
    }

    if(weight_total > 0)
    {
        image_error = (int16)(weighted_sum / weight_total);
    }
    else
    {
        image_error = 0;
    }

    return image_error;
}

//-------------------------------------------------------------------------------------------------------------------
// 函数简介      一键执行全部图像处理流水线
// 备注信息      大津法→二值化→边线搜索→中线计算→偏差计算
//-------------------------------------------------------------------------------------------------------------------
void image_process_all(void)
{
    uint8 threshold = image_otsu_threshold();
    image_binarize(threshold);
    image_find_edges();
    image_calc_centerline();
    image_calc_error();
}
