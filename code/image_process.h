/*********************************************************************************************************************
* 文件名称          image_process
* 备注              摄像头图像处理 — 大津法二值化 + 边线搜索 + 中线偏差计算
*                   基于逐飞演示车模思路：分区大津法 + 黑白跳变边线提取
********************************************************************************************************************/

#ifndef _image_process_h_
#define _image_process_h_

//===================================================图像参数=========================================================
#define IMG_W                       MT9V03X_W       // 188
#define IMG_H                       MT9V03X_H       // 120
#define IMG_CENTER                  (IMG_W / 2)     // 94  图像中心列

// 边线搜索有效行范围（近处到远处）
#define EDGE_SEARCH_START_ROW       (IMG_H - 5)     // 115  从底部开始（近处）
#define EDGE_SEARCH_END_ROW         (20)            // 20   到顶部结束（远处）

// 边线丢失标记
#define EDGE_LOST_LEFT              (0)
#define EDGE_LOST_RIGHT             (IMG_W - 1)

//===================================================全局变量=========================================================
extern uint8  image_binary[IMG_H][IMG_W];           // 二值化图像 (0/255)
extern int16  left_edge[IMG_H];                     // 左边线X坐标
extern int16  right_edge[IMG_H];                    // 右边线X坐标
extern int16  center_line[IMG_H];                   // 中线X坐标
extern int16  image_error;                          // 加权中线偏差（正=偏右，负=偏左）
extern uint8  image_threshold;                      // 大津法计算的阈值

//===================================================函数声明=========================================================
uint8 image_otsu_threshold(void);                   // 分区大津法计算阈值
void  image_binarize(uint8 threshold);              // 用阈值对图像二值化
void  image_find_edges(void);                       // 逐行搜索左右边线
void  image_calc_centerline(void);                  // 计算中线
int16 image_calc_error(void);                       // 加权偏差计算
void  image_process_all(void);                      // 一键执行全部图像处理流水线

#endif
