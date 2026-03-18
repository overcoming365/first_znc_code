/*********************************************************************************************************************
* 文件名称          node_detect
* 备注              节点检测与路径规划
*                   参考逐飞演示车模浅析 2.2/2.3节：
*                   拐点检测 + 矩形边框 + 节点状态机 + 标准角度法
********************************************************************************************************************/

#ifndef _node_detect_h_
#define _node_detect_h_

//===================================================参数配置=========================================================
#define CORNER_THRESHOLD            (15)            // 边线X坐标变化量阈值，大于此值判定为拐点
#define JUNCTION_RECT_SIZE          (15)            // 拐点矩形边框半尺寸(像素)
#define JUNCTION_EDGE_THRESHOLD     (3)             // 矩形边框上跳变点数量阈值

#define TURN_ANGLE_TOLERANCE        (15.0f)         // 转向完成角度容差(°)

#define TURN_PLAN_MAX               (50)            // 最大路径规划节点数

//===================================================状态定义=========================================================
typedef enum
{
    NODE_NONE = 0,                                  // 正常循迹
    NODE_DETECTED,                                  // 检测到节点
    NODE_TURNING,                                   // 正在转向
    NODE_COMPLETE,                                  // 转向完成
} node_state_enum;

typedef enum
{
    TURN_LEFT = 0,                                  // 左转
    TURN_RIGHT,                                     // 右转
    TURN_STRAIGHT,                                  // 直行
} turn_dir_enum;

//===================================================全局变量=========================================================
extern node_state_enum  node_state;                 // 当前节点状态
extern int16            node_error_offset;          // 节点处中线偏置量
extern uint8            turn_plan_index;            // 当前路径规划索引
extern turn_dir_enum    turn_plan[TURN_PLAN_MAX];   // 路径规划数组
extern uint8            turn_plan_count;            // 路径规划节点总数
extern float            target_angle;               // 目标标准角度

//===================================================函数声明=========================================================
void  node_init(void);                              // 初始化节点检测
uint8 node_find_corner(int16 *corner_row);          // 检测拐点，返回1=找到，corner_row为拐点行
uint8 node_check_junction(int16 corner_row);        // 矩形边框检测有路方向数
void  node_process(void);                           // 节点处理状态机（每帧调用）

#endif
