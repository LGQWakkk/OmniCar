#pragma once

#include "system.h"
#include "tim.h"
#include "main.h"

// 根据实际定时器频率和分频值设置自动重装载数值
#define MOTOR_TIM2_ARR 999
#define MOTOR_TIM3_ARR 999
#define MOTOR_TIM5_ARR 999
// 定义电机索引 可改变电机顺序
#define MOTOR1 0
#define MOTOR2 1
#define MOTOR3 2
#define MOTOR4 3

bool motor_set_us(uint8_t motor, uint16_t forward_us, uint16_t backward_us);
bool motor_set_norm(uint8_t motor, float norm, bool use_break);
void motor_tim_start(void);
void motor_tim_stop(void);
void motor_open_stop(void);
void motor_break_stop(void);
void motor_set_xyz(float x, float y, float z, bool use_break);
