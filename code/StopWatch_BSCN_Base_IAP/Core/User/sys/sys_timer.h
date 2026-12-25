#ifndef __SYS_TIMER_H__
#define __SYS_TIMER_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"

extern volatile uint32_t SysTick_counter;

/** Initialize the SysTick millisecond interrupt / 初始化 SysTick 毫秒中断. */
void Sys_Tick_Interrupt_Init(void);

/** Get the millisecond tick count / 获取毫秒计数值. */
uint32_t millis(void);

#ifdef __cplusplus
}
#endif

#endif /* __SYS_TIMER_H__ */
