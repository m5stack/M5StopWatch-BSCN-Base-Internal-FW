#include "sys_timer.h"

volatile uint32_t SysTick_counter = 0;

void Sys_Tick_Interrupt_Init(void)
{
    uint32_t systick_timeout = 0;

    while (SysTick_Config(SystemCoreClock / 1000U) != 0U)
    {
        systick_timeout++;
        if (systick_timeout > 12000U)
        {
            NVIC_SystemReset();
        }
    }     
}

uint32_t Get_SysTick_Counter(void)
{
    return SysTick_counter;
}
