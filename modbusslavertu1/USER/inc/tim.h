#ifndef __TIM_H
#define __TIM_H

#include "stm32f4xx_hal.h"

// 定时器相关定义
#define TIMX_INT                       TIM3
#define TIMX_INT_IRQn                  TIM3_IRQn
#define TIMX_INT_IRQHandler            TIM3_IRQHandler

void tim_timx_int_init(uint16_t arr, uint16_t psc);        /* 定时器 定时中断初始化函数 */

#endif
