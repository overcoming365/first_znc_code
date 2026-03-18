/*********************************************************************************************************************
* 文件名称          motor_control
* 备注              转向控制（双PD）与速度控制（串级PID）
*                   参考逐飞演示车模浅析 2.4/2.5节
********************************************************************************************************************/

#include "zf_common_headfile.h"
#include "cyt2bl3_driver.h"
#include "gyro_angle.h"
#include "node_detect.h"
#include "motor_control.h"
#include <math.h>

int16 steer_value      = 0;
int16 motor_left_duty  = 0;
int16 motor_right_duty = 0;
uint8 motor_enable_flag = 0;
int16 speed_target     = SPEED_BASE;

static int16 last_error = 0;                        // 上一次偏差（转向微分用）

// 速度PID内部变量（左右电机各一组）
static float speed_integral_left  = 0.0f;
static float speed_integral_right = 0.0f;
static int16 speed_last_err_left  = 0;
static int16 speed_last_err_right = 0;

//-------------------------------------------------------------------------------------------------------------------
// 函数简介      限幅函数
//-------------------------------------------------------------------------------------------------------------------
static int16 limit_value(int16 value, int16 min_val, int16 max_val)
{
    if(value > max_val)  return max_val;
    if(value < min_val)  return min_val;
    return value;
}

//-------------------------------------------------------------------------------------------------------------------
// 函数简介      双PD转向控制
// 参数说明      error   图像偏差（含节点偏置后的值）
// 返回参数      int16   差速值
// 备注信息      公式（文章2.4节）：
//              转角 = err*KP + err*|err|*KP2 + (err-last_err)*KD + gyro_z*GKD
//              双PD的核心：err*|err|*KP2 使P量成为非线性映射
//              偏差小时P量小（柔和），偏差大时P量陡增（犀利）
//-------------------------------------------------------------------------------------------------------------------
int16 steering_dual_pd(int16 error)
{
    float err  = (float)error;
    float derr = (float)(error - last_error);
    float abs_err = fabsf(err);

    // 双PD公式
    float steer = err * STEER_KP
                + err * abs_err * STEER_KP2
                + derr * STEER_KD
                + gyro_yaw_rate * STEER_GKD;

    last_error = error;

    steer_value = limit_value((int16)steer, -MOTOR_OUTPUT_MAX, MOTOR_OUTPUT_MAX);
    return steer_value;
}

//-------------------------------------------------------------------------------------------------------------------
// 函数简介      速度PID闭环（增量式，左右电机独立控制）
// 参数说明      target_left    左电机目标速度
// 参数说明      actual_left    左电机实际速度（CYT2BL3返回）
// 参数说明      target_right   右电机目标速度
// 参数说明      actual_right   右电机实际速度（CYT2BL3返回）
// 备注信息      串级控制结构（文章2.5节）：
//              目标速度±差速值 → 左右电机目标 → PID闭环 → 占空比
//-------------------------------------------------------------------------------------------------------------------
void speed_pid_calc(int16 target_left, int16 actual_left,
                    int16 target_right, int16 actual_right)
{
    // 左电机PID
    {
        int16 err = target_left - actual_left;
        speed_integral_left += (float)err * SPEED_KI;

        // 积分限幅
        if(speed_integral_left > SPEED_INTEGRAL_MAX)
            speed_integral_left = SPEED_INTEGRAL_MAX;
        if(speed_integral_left < -SPEED_INTEGRAL_MAX)
            speed_integral_left = -SPEED_INTEGRAL_MAX;

        float output = (float)err * SPEED_KP
                     + speed_integral_left
                     + (float)(err - speed_last_err_left) * SPEED_KD_S;

        motor_left_duty = limit_value((int16)output, -MOTOR_OUTPUT_MAX, MOTOR_OUTPUT_MAX);
        speed_last_err_left = err;
    }

    // 右电机PID
    {
        int16 err = target_right - actual_right;
        speed_integral_right += (float)err * SPEED_KI;

        if(speed_integral_right > SPEED_INTEGRAL_MAX)
            speed_integral_right = SPEED_INTEGRAL_MAX;
        if(speed_integral_right < -SPEED_INTEGRAL_MAX)
            speed_integral_right = -SPEED_INTEGRAL_MAX;

        float output = (float)err * SPEED_KP
                     + speed_integral_right
                     + (float)(err - speed_last_err_right) * SPEED_KD_S;

        motor_right_duty = limit_value((int16)output, -MOTOR_OUTPUT_MAX, MOTOR_OUTPUT_MAX);
        speed_last_err_right = err;
    }
}

//-------------------------------------------------------------------------------------------------------------------
// 函数简介      综合电机输出
// 参数说明      error   图像偏差（已含节点偏置）
// 备注信息      串级控制流程：
//              1. 双PD得到差速值
//              2. 偏差大时减速
//              3. 目标速度±差速值 → 左右电机目标
//              4. 速度PID闭环
//              5. 输出给CYT2BL3
//-------------------------------------------------------------------------------------------------------------------
void motor_output(int16 error)
{
    if(!motor_enable_flag)
    {
        motor_stop();
        return;
    }

    // 1. 双PD转向控制
    int16 diff = steering_dual_pd(error);

    // 2. 弯道减速：偏差大时降低基础速度
    int16 abs_error = (error > 0) ? error : -error;
    int16 current_speed = speed_target;
    if(abs_error > SPEED_ERROR_THRESHOLD)
    {
        float ratio = 1.0f - (float)(abs_error - SPEED_ERROR_THRESHOLD) / 100.0f * (1.0f - SPEED_TURN_RATIO);
        if(ratio < SPEED_TURN_RATIO)
            ratio = SPEED_TURN_RATIO;
        current_speed = (int16)((float)speed_target * ratio);
    }

    // 3. 差速分配：左电机=基础+差速，右电机=基础-差速
    int16 target_left  = current_speed + diff;
    int16 target_right = current_speed - diff;

    // 4. 速度PID闭环
    speed_pid_calc(target_left,  cyt2bl3_speed_left,
                   target_right, cyt2bl3_speed_right);

    // 5. 输出给CYT2BL3
    cyt2bl3_set_duty(motor_left_duty, motor_right_duty);
}

//-------------------------------------------------------------------------------------------------------------------
// 函数简介      电机停止
//-------------------------------------------------------------------------------------------------------------------
void motor_stop(void)
{
    motor_left_duty  = 0;
    motor_right_duty = 0;
    speed_integral_left  = 0.0f;
    speed_integral_right = 0.0f;
    cyt2bl3_set_duty(0, 0);
}
