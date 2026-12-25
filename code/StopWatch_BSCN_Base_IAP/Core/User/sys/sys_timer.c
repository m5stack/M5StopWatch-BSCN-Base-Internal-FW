#include "sys_timer.h"

volatile uint32_t SysTick_counter = 0U;

void Sys_Tick_Interrupt_Init(void)
{
    /* 24 MHz / 1 kHz = 24000 CPU cycles per millisecond. */
    /* 24 MHz / 1 kHz = 每毫秒 24000 个 CPU 周期。 */
    while (SysTick_Config(24000U) != 0U) {
        NVIC_SystemReset();
    }
}

uint32_t millis(void)
{
    /* Return elapsed milliseconds / 返回经过的毫秒数. */
    return SysTick_counter;
}
