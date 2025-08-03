#include "motor.h"

// 使用BDR6127作为电机驱动芯片 H桥驱动
// SOP8 封装最大持续电流 5.0A， 峰值 8A
// 工作电压范围： 3.0V-18.0V
// 输入控制脚 BI / FI 的频率不能超过 50kHz, tH + tL > 20us。 同时需要注意， tH 和 tL都不能小于 100ns；
// tH tL分别为输入PWM信号的高电平和低电平脉宽
// 在 VCC 上电之前，BI / FI 必须保持低电平或无输入高阻状态，不能对 BI / FI 输入高电平
// 直到 VCC 上电并延时 3ms (tD) 后， 才能对 BI / FI 进行逻辑控制
// 当两个输入引脚有一个为高电平 另一个为低电平的时候 为正常前进或者是后退
// 当两个输入引脚都为高电平的时候 为刹车状态(电机短路)
// 当两个输入引脚都为低电平的时候 为停止状态(电机开路)
// 所以存在两种驱动模式: 滑行停止和刹车停止
// 对于PWM信号频率 可以使用10KHz period=100us
// 对于STM32F401来说 定时器计数频率设置为 1MHz
// 实际使用分频值为6 定时器计数频率为14MHZ PWM信号周期为14KHz
// 使用分频值14 定时器计数频率为6MHz PWM信号周期为6KHz
// 使用分频值28 定时器计数频率为3MHz PWM信号周期为3KHz

// 电机位置
// M1 M3
// M4 M2

// TIM PWM 分配
// M1+ TIM3 CH1
// M1- TIM3 CH2
// M2+ TIM3 CH3
// M2- TIM3 CH4
// M3+ TIM2 CH1
// M3- TIM2 CH2
// M4+ TIM5 CH1
// M4- TIM5 CH2

// 直接设置电机PWM比较数值
// 注意确保数值正确 此函数不含检查过程
bool motor_set_us(uint8_t motor, uint16_t forward_us, uint16_t backward_us)
{
    switch(motor){
        case MOTOR1:
            LL_TIM_OC_SetCompareCH1(TIM3, forward_us);
            LL_TIM_OC_SetCompareCH2(TIM3, backward_us);
            break;
        case MOTOR2:
            LL_TIM_OC_SetCompareCH3(TIM3, forward_us);
            LL_TIM_OC_SetCompareCH4(TIM3, backward_us);
            break;
        case MOTOR3:
            LL_TIM_OC_SetCompareCH1(TIM2, forward_us);
            LL_TIM_OC_SetCompareCH2(TIM2, backward_us);
            break;
        case MOTOR4:
            LL_TIM_OC_SetCompareCH1(TIM5, forward_us);
            LL_TIM_OC_SetCompareCH2(TIM5, backward_us);
            break;
        default:
            return false;
    }
    return true;
}

// 电机停止(开路模式)
void motor_open_stop(void)
{
    LL_TIM_OC_SetCompareCH1(TIM3, 0);
    LL_TIM_OC_SetCompareCH2(TIM3, 0);
    LL_TIM_OC_SetCompareCH3(TIM3, 0);
    LL_TIM_OC_SetCompareCH4(TIM3, 0);
    LL_TIM_OC_SetCompareCH1(TIM2, 0);
    LL_TIM_OC_SetCompareCH2(TIM2, 0);
    LL_TIM_OC_SetCompareCH1(TIM5, 0);
    LL_TIM_OC_SetCompareCH2(TIM5, 0);
}

// 电机停止(刹车模式)
void motor_break_stop(void)
{
    LL_TIM_OC_SetCompareCH1(TIM3, MOTOR_TIM3_ARR);
    LL_TIM_OC_SetCompareCH2(TIM3, MOTOR_TIM3_ARR);
    LL_TIM_OC_SetCompareCH3(TIM3, MOTOR_TIM3_ARR);
    LL_TIM_OC_SetCompareCH4(TIM3, MOTOR_TIM3_ARR);
    LL_TIM_OC_SetCompareCH1(TIM2, MOTOR_TIM2_ARR);
    LL_TIM_OC_SetCompareCH2(TIM2, MOTOR_TIM2_ARR);
    LL_TIM_OC_SetCompareCH1(TIM5, MOTOR_TIM5_ARR);
    LL_TIM_OC_SetCompareCH2(TIM5, MOTOR_TIM5_ARR);
}

// 直接设置电机归一化油门 数值范围-1~1
bool motor_set_norm(uint8_t motor, float norm, bool use_break)
{
    norm = norm > 1.0? 1.0 : norm;
    norm = norm < -1.0? -1.0 : norm;
    switch(motor){
        case MOTOR1:
            if(norm >= 0){//forward
                if(use_break){//forward break
                    LL_TIM_OC_SetCompareCH1(TIM3, MOTOR_TIM3_ARR); //HIGH
                    LL_TIM_OC_SetCompareCH2(TIM3, (uint16_t)((1.0f-norm)*(float)MOTOR_TIM3_ARR)); //PWM
                }else{//forward slide
                    LL_TIM_OC_SetCompareCH1(TIM3, (uint16_t)((norm)*(float)MOTOR_TIM3_ARR)); //PWM
                    LL_TIM_OC_SetCompareCH2(TIM3, 0); //LOW
                }
            }else{//backward
                norm = -norm;
                if(use_break){//backward break
                    LL_TIM_OC_SetCompareCH2(TIM3, MOTOR_TIM3_ARR); //HIGH
                    LL_TIM_OC_SetCompareCH1(TIM3, (uint16_t)((1.0f-norm)*(float)MOTOR_TIM3_ARR)); //PWM
                }else{//backward slide
                    LL_TIM_OC_SetCompareCH2(TIM3, (uint16_t)((norm)*(float)MOTOR_TIM3_ARR)); //PWM
                    LL_TIM_OC_SetCompareCH1(TIM3, 0); //LOW
                }
            }
            break;
        case MOTOR2:
            if(norm >= 0){//forward
                if(use_break){//forward break
                    LL_TIM_OC_SetCompareCH3(TIM3, MOTOR_TIM3_ARR); //HIGH
                    LL_TIM_OC_SetCompareCH4(TIM3, (uint16_t)((1.0f-norm)*(float)MOTOR_TIM3_ARR)); //PWM
                }else{//forward slide
                    LL_TIM_OC_SetCompareCH3(TIM3, (uint16_t)((norm)*(float)MOTOR_TIM3_ARR)); //PWM
                    LL_TIM_OC_SetCompareCH4(TIM3, 0); //LOW
                }
            }else{//backward
                norm = -norm;
                if(use_break){//backward break
                    LL_TIM_OC_SetCompareCH4(TIM3, MOTOR_TIM3_ARR); //HIGH
                    LL_TIM_OC_SetCompareCH3(TIM3, (uint16_t)((1.0f-norm)*(float)MOTOR_TIM3_ARR)); //PWM
                }else{//backward slide
                    LL_TIM_OC_SetCompareCH4(TIM3, (uint16_t)((norm)*(float)MOTOR_TIM3_ARR)); //PWM
                    LL_TIM_OC_SetCompareCH3(TIM3, 0); //LOW
                }
            }
            break;
        case MOTOR3:
            if(norm >= 0){//forward
                if(use_break){//forward break
                    LL_TIM_OC_SetCompareCH1(TIM2, MOTOR_TIM2_ARR); //HIGH
                    LL_TIM_OC_SetCompareCH2(TIM2, (uint16_t)((1.0f-norm)*(float)MOTOR_TIM2_ARR)); //PWM
                }else{//forward slide
                    LL_TIM_OC_SetCompareCH1(TIM2, (uint16_t)((norm)*(float)MOTOR_TIM2_ARR)); //PWM
                    LL_TIM_OC_SetCompareCH2(TIM2, 0); //LOW
                }
            }else{//backward
                norm = -norm;
                if(use_break){//backward break
                    LL_TIM_OC_SetCompareCH2(TIM2, MOTOR_TIM2_ARR); //HIGH
                    LL_TIM_OC_SetCompareCH1(TIM2, (uint16_t)((1.0f-norm)*(float)MOTOR_TIM2_ARR)); //PWM
                }else{//backward slide
                    LL_TIM_OC_SetCompareCH2(TIM2, (uint16_t)((norm)*(float)MOTOR_TIM2_ARR)); //PWM
                    LL_TIM_OC_SetCompareCH1(TIM2, 0); //LOW
                }
            }
            break;
        case MOTOR4:
            if(norm >= 0){//forward
                if(use_break){//forward break
                    LL_TIM_OC_SetCompareCH1(TIM5, MOTOR_TIM5_ARR); //HIGH
                    LL_TIM_OC_SetCompareCH2(TIM5, (uint16_t)((1.0f-norm)*(float)MOTOR_TIM5_ARR)); //PWM
                }else{//forward slide
                    LL_TIM_OC_SetCompareCH1(TIM5, (uint16_t)((norm)*(float)MOTOR_TIM5_ARR)); //PWM
                    LL_TIM_OC_SetCompareCH2(TIM5, 0); //LOW
                }
            }else{//backward
                norm = -norm;
                if(use_break){//backward break
                    LL_TIM_OC_SetCompareCH2(TIM5, MOTOR_TIM5_ARR); //HIGH
                    LL_TIM_OC_SetCompareCH1(TIM5, (uint16_t)((1.0f-norm)*(float)MOTOR_TIM5_ARR)); //PWM
                }else{//backward slide
                    LL_TIM_OC_SetCompareCH2(TIM5, (uint16_t)((norm)*(float)MOTOR_TIM5_ARR)); //PWM
                    LL_TIM_OC_SetCompareCH1(TIM5, 0); //LOW
                }
            }
            break;
        default:
            return false;
    }
    return true;
}

// 启动所有电机定时器以及相应输出
void motor_tim_start(void)
{
    // TIM2 Motor3
    LL_TIM_ClearFlag_UPDATE(TIM2);
    LL_TIM_CC_EnableChannel(TIM2, LL_TIM_CHANNEL_CH1);
    LL_TIM_CC_EnableChannel(TIM2, LL_TIM_CHANNEL_CH2);
    LL_TIM_EnableAllOutputs(TIM2);
    LL_TIM_EnableCounter(TIM2);
    // TIM3 Motor1 Motor2
    LL_TIM_ClearFlag_UPDATE(TIM3);
    LL_TIM_CC_EnableChannel(TIM3, LL_TIM_CHANNEL_CH1);
    LL_TIM_CC_EnableChannel(TIM3, LL_TIM_CHANNEL_CH2);
    LL_TIM_CC_EnableChannel(TIM3, LL_TIM_CHANNEL_CH3);
    LL_TIM_CC_EnableChannel(TIM3, LL_TIM_CHANNEL_CH4);
    LL_TIM_EnableAllOutputs(TIM3);
    LL_TIM_EnableCounter(TIM3);
    // TIM5 Motor4
    LL_TIM_ClearFlag_UPDATE(TIM5);
    LL_TIM_CC_EnableChannel(TIM5, LL_TIM_CHANNEL_CH1);
    LL_TIM_CC_EnableChannel(TIM5, LL_TIM_CHANNEL_CH2);
    LL_TIM_EnableAllOutputs(TIM5);
    LL_TIM_EnableCounter(TIM5);
}

// 停止所有电机定时器以及相应输出
void motor_tim_stop(void)
{
    // TIM2 Motor3
    LL_TIM_DisableCounter(TIM2);
    LL_TIM_DisableAllOutputs(TIM2);
    LL_TIM_CC_DisableChannel(TIM2, LL_TIM_CHANNEL_CH1);
    LL_TIM_CC_DisableChannel(TIM2, LL_TIM_CHANNEL_CH2);
    // TIM3 Motor1 Motor2
    LL_TIM_DisableCounter(TIM3);
    LL_TIM_DisableAllOutputs(TIM3);
    LL_TIM_CC_DisableChannel(TIM3, LL_TIM_CHANNEL_CH1);
    LL_TIM_CC_DisableChannel(TIM3, LL_TIM_CHANNEL_CH2);
    LL_TIM_CC_DisableChannel(TIM3, LL_TIM_CHANNEL_CH3);
    LL_TIM_CC_DisableChannel(TIM3, LL_TIM_CHANNEL_CH4);
    // TIM5 Motor4
    LL_TIM_DisableCounter(TIM5);
    LL_TIM_DisableAllOutputs(TIM5);
    LL_TIM_CC_DisableChannel(TIM5, LL_TIM_CHANNEL_CH1);
    LL_TIM_CC_DisableChannel(TIM5, LL_TIM_CHANNEL_CH2);
}

// 20250803 简易麦轮电机动力分配器

// 定义机体右侧为X轴正方向
// 机体前方为Y轴正方向
// 机体上方为Z轴正方向

// X轴正向为向右移动
// Y轴正向为向前移动
// Z轴正向为逆时针旋转(右手螺旋)
#define M1_X_SCALE ( 1.0f)
#define M2_X_SCALE ( 1.0f)
#define M3_X_SCALE (-1.0f)
#define M4_X_SCALE (-1.0f)

#define M1_Y_SCALE (1.0f)
#define M2_Y_SCALE (1.0f)
#define M3_Y_SCALE (1.0f)
#define M4_Y_SCALE (1.0f)

#define M1_Z_SCALE (-1.0f)
#define M2_Z_SCALE ( 1.0f)
#define M3_Z_SCALE ( 1.0f)
#define M4_Z_SCALE (-1.0f)

static float m1, m2, m3, m4;
static float motor_raw_max, motor_raw_min;
void motor_set_xyz(float x, float y, float z, bool use_break)
{
    // 归一化输入限幅
    x = x > 1.0f ? 1.0f : x;x = x < -1.0f? -1.0f : x;
    y = y > 1.0f ? 1.0f : y;y = y < -1.0f? -1.0f : y;
    z = z > 1.0f ? 1.0f : z;z = z < -1.0f? -1.0f : z;
    // 动力分配
    m1 = x * M1_X_SCALE + y * M1_Y_SCALE + z * M1_Z_SCALE;
    m2 = x * M2_X_SCALE + y * M2_Y_SCALE + z * M2_Z_SCALE;
    m3 = x * M3_X_SCALE + y * M3_Y_SCALE + z * M3_Z_SCALE;
    m4 = x * M4_X_SCALE + y * M4_Y_SCALE + z * M4_Z_SCALE;
    // 动力缩放
    motor_raw_max = 0.0f;
    motor_raw_min = 0.0f;
    motor_raw_max = (m1 > motor_raw_max)? m1 : motor_raw_max;
    motor_raw_max = (m2 > motor_raw_max)? m2 : motor_raw_max;
    motor_raw_max = (m3 > motor_raw_max)? m3 : motor_raw_max;
    motor_raw_max = (m4 > motor_raw_max)? m4 : motor_raw_max;
    motor_raw_min = (m1 < motor_raw_min)? m1 : motor_raw_min;
    motor_raw_min = (m2 < motor_raw_min)? m2 : motor_raw_min;
    motor_raw_min = (m3 < motor_raw_min)? m3 : motor_raw_min;
    motor_raw_min = (m4 < motor_raw_min)? m4 : motor_raw_min;
    // 动力归一化分配
    if(motor_raw_max > 1.0f){
        m1 /= motor_raw_max;
        m2 /= motor_raw_max;
        m3 /= motor_raw_max;
        m4 /= motor_raw_max;
    }
    if(motor_raw_min < -1.0f){
        m1 /= -motor_raw_min;
        m2 /= -motor_raw_min;
        m3 /= -motor_raw_min;
        m4 /= -motor_raw_min;
    }
    // 电机输出
    motor_set_norm(MOTOR1, m1, use_break);
    motor_set_norm(MOTOR2, m2, use_break);
    motor_set_norm(MOTOR3, m3, use_break);
    motor_set_norm(MOTOR4, m4, use_break);
}
