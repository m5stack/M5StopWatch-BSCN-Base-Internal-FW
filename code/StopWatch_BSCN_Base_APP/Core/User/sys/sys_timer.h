#ifndef __SYS_TIMER_H__
#define __SYS_TIMER_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"

extern volatile uint32_t SysTick_counter;

void Sys_Tick_Interrupt_Init(void);
uint32_t Get_SysTick_Counter(void);

#ifdef __cplusplus
}
#endif

#endif /* __SYS_TIMER_H__ */
