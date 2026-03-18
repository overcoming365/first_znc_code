/*********************************************************************************************************************
* 文件名称          node_detect
* 备注              节点检测与路径规划
*                   参考逐飞演示车模浅析 2.2/2.3节
********************************************************************************************************************/

#include "zf_common_headfile.h"
#include "image_process.h"
#include "gyro_angle.h"
#include "node_detect.h"
#include <math.h>

node_state_enum  node_state       = NODE_NONE;
int16            node_error_offset = 0;             // 节点处中线偏置量（正=向右偏置，负=向左偏置）
uint8            turn_plan_index  = 0;
uint8            turn_plan_count  = 0;
float            target_angle     = 0.0f;

// 路径规划数组 — 用户根据赛道提前设定每个节点的转向方向
// 比赛前一周公布赛道后，手动填入
turn_dir_enum turn_plan[TURN_PLAN_MAX] = {
    TURN_RIGHT,     // 节点0：右转
    TURN_LEFT,      // 节点1：左转
    TURN_STRAIGHT,  // 节点2：直行
    // ... 根据赛道继续添加
};

//-------------------------------------------------------------------------------------------------------------------
// 函数简介      初始化节点检测
//-------------------------------------------------------------------------------------------------------------------
void node_init(void)
{
    node_state = NODE_NONE;
    node_error_offset = 0;
    turn_plan_index = 0;
    // turn_plan_count 需要用户根据赛道设定
    // 示例：turn_plan_count = 3;
}

//-------------------------------------------------------------------------------------------------------------------
// 函数简介      检测拐点（绿色拐点）
// 参数说明      corner_row  输出参数，拐点所在行号
// 返回参数      uint8       1=找到拐点  0=未找到
// 备注信息      从底部往上逐行检测左右边线X坐标的变化量
//              当变化量大于阈值，判定为拐点
//-------------------------------------------------------------------------------------------------------------------
uint8 node_find_corner(int16 *corner_row)
{
    // 左边线拐点检测
    for(int16 row = EDGE_SEARCH_START_ROW - 2; row >= EDGE_SEARCH_END_ROW + 2; row--)
    {
        int16 diff_left  = left_edge[row] - left_edge[row + 2];
        int16 diff_right = right_edge[row] - right_edge[row + 2];

        // 左边线突变（向右跳）或右边线突变（向左跳）
        if(diff_left > CORNER_THRESHOLD || diff_right < -CORNER_THRESHOLD)
        {
            *corner_row = row;
            return 1;
        }
        if(diff_left < -CORNER_THRESHOLD || diff_right > CORNER_THRESHOLD)
        {
            *corner_row = row;
            return 1;
        }
    }

    return 0;
}

//-------------------------------------------------------------------------------------------------------------------
// 函数简介      矩形边框检测有路方向数
// 参数说明      corner_row  拐点所在行
// 返回参数      uint8       检测到的有路方向数 (0~4)
// 备注信息      以拐点为中心做矩形边框，检测上/下/左/右四个方向
//              每条边上扫描黑白跳变，有跳变且白色区域足够宽则判定该方向有路
//-------------------------------------------------------------------------------------------------------------------
uint8 node_check_junction(int16 corner_row)
{
    uint8 road_count = 0;
    int16 center_col = center_line[corner_row];
    int16 rect_top   = corner_row - JUNCTION_RECT_SIZE;
    int16 rect_bot   = corner_row + JUNCTION_RECT_SIZE;
    int16 rect_left  = center_col - JUNCTION_RECT_SIZE;
    int16 rect_right = center_col + JUNCTION_RECT_SIZE;

    // 边界保护
    if(rect_top < 0)        rect_top = 0;
    if(rect_bot >= IMG_H)   rect_bot = IMG_H - 1;
    if(rect_left < 0)       rect_left = 0;
    if(rect_right >= IMG_W) rect_right = IMG_W - 1;

    // 检测上边（向前方向有路）
    {
        uint8 white_count = 0;
        for(int16 col = rect_left; col <= rect_right; col++)
        {
            if(image_binary[rect_top][col] == 255)
                white_count++;
        }
        if(white_count >= JUNCTION_EDGE_THRESHOLD)
            road_count++;
    }

    // 检测下边（来时的方向）
    {
        uint8 white_count = 0;
        for(int16 col = rect_left; col <= rect_right; col++)
        {
            if(image_binary[rect_bot][col] == 255)
                white_count++;
        }
        if(white_count >= JUNCTION_EDGE_THRESHOLD)
            road_count++;
    }

    // 检测左边
    {
        uint8 white_count = 0;
        for(int16 row = rect_top; row <= rect_bot; row++)
        {
            if(image_binary[row][rect_left] == 255)
                white_count++;
        }
        if(white_count >= JUNCTION_EDGE_THRESHOLD)
            road_count++;
    }

    // 检测右边
    {
        uint8 white_count = 0;
        for(int16 row = rect_top; row <= rect_bot; row++)
        {
            if(image_binary[row][rect_right] == 255)
                white_count++;
        }
        if(white_count >= JUNCTION_EDGE_THRESHOLD)
            road_count++;
    }

    return road_count;
}

//-------------------------------------------------------------------------------------------------------------------
// 函数简介      计算角度差（考虑360°环绕）
//-------------------------------------------------------------------------------------------------------------------
static float angle_diff(float a, float b)
{
    float diff = a - b;
    if(diff > 180.0f)  diff -= 360.0f;
    if(diff < -180.0f) diff += 360.0f;
    return diff;
}

//-------------------------------------------------------------------------------------------------------------------
// 函数简介      节点处理状态机
// 备注信息      每帧图像处理后调用
//              状态流程：NONE → DETECTED → TURNING → COMPLETE → NONE
//-------------------------------------------------------------------------------------------------------------------
void node_process(void)
{
    int16 corner_row;
    float current_yaw;

    switch(node_state)
    {
        case NODE_NONE:
            // 正常循迹，尝试检测拐点
            node_error_offset = 0;

            if(node_find_corner(&corner_row))
            {
                uint8 road_count = node_check_junction(corner_row);

                // 路数>=3 判定为节点（T字或十字路口）
                // 路数==2 且边线突变判定为直角弯
                if(road_count >= 3 || road_count == 2)
                {
                    node_state = NODE_DETECTED;
                }
            }
            break;

        case NODE_DETECTED:
            // 节点已检测到，根据路径规划数组确定转向方向
            if(turn_plan_index < turn_plan_count)
            {
                turn_dir_enum dir = turn_plan[turn_plan_index];
                current_yaw = gyro_get_yaw();

                switch(dir)
                {
                    case TURN_LEFT:
                        // 目标角度 = 当前角度 + 90°（左转90°）
                        target_angle = current_yaw + 90.0f;
                        if(target_angle >= 360.0f) target_angle -= 360.0f;
                        // 中线向左偏置，引导车辆左转
                        node_error_offset = -30;
                        break;

                    case TURN_RIGHT:
                        // 目标角度 = 当前角度 - 90°（右转90°）
                        target_angle = current_yaw - 90.0f;
                        if(target_angle < 0.0f) target_angle += 360.0f;
                        // 中线向右偏置
                        node_error_offset = 30;
                        break;

                    case TURN_STRAIGHT:
                        // 直行，保持当前角度
                        target_angle = current_yaw;
                        node_error_offset = 0;
                        break;
                }

                turn_plan_index++;
                node_state = NODE_TURNING;
            }
            else
            {
                // 路径规划已用完，直行
                node_error_offset = 0;
                node_state = NODE_NONE;
            }
            break;

        case NODE_TURNING:
            // 正在转向，检查是否转到目标角度
            current_yaw = gyro_get_yaw();

            if(fabsf(angle_diff(current_yaw, target_angle)) < TURN_ANGLE_TOLERANCE)
            {
                // 转向完成
                node_state = NODE_COMPLETE;
                node_error_offset = 0;
            }
            // 否则保持偏置继续转向
            break;

        case NODE_COMPLETE:
            // 转向完成，恢复正常循迹
            node_error_offset = 0;
            node_state = NODE_NONE;
            break;

        default:
            node_state = NODE_NONE;
            break;
    }
}
