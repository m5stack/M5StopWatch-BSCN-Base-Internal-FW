/**
  ******************************************************************************
  * @file    main.c
  * @author  MCU Application Team
  * @brief   Main program body
  ******************************************************************************
  * @attention
  *
  * <h2><center>&copy; Copyright (c) 2023 Puya Semiconductor Co.
  * All rights reserved.</center></h2>
  *
  * This software component is licensed by Puya under BSD 3-Clause license,
  * the "License"; You may not use this file except in compliance with the
  * License. You may obtain a copy of the License at:
  *                        opensource.org/licenses/BSD-3-Clause
  *
  ******************************************************************************
  * @attention
  *
  * <h2><center>&copy; Copyright (c) 2016 STMicroelectronics.
  * All rights reserved.</center></h2>
  *
  * This software component is licensed by ST under BSD 3-Clause license,
  * the "License"; You may not use this file except in compliance with the
  * License. You may obtain a copy of the License at:
  *                        opensource.org/licenses/BSD-3-Clause
  *
  ******************************************************************************
  */

/* Includes ------------------------------------------------------------------*/
#include "main.h"

#include "gpio.h"
#include "iwdg.h"
#include "protocol.h"
#include "py32l020_ll_iwdg.h"
#include "py32l020_ll_usart.h"
#include "py32l020_ll_utils.h"
#include "sys_timer.h"
#include "uart.h"

/* Private define ------------------------------------------------------------*/
#define APP_BOOT_ADDR 0x08000000U
#define APP_BOOT_SIZE 0x1000U
/* Private variables ---------------------------------------------------------*/
static volatile uint8_t boot_jump_pending = 0U;
/* Private user code ---------------------------------------------------------*/
/* Private macro -------------------------------------------------------------*/
/* Private function prototypes -----------------------------------------------*/
static void APP_SystemClockConfig(void);
static void APP_JumpToBoot(void);
uint32_t tick = 0;
/**
  * @brief  Application Entry Function.
  * @param  None
  * @retval int
  */
int main(void)
{
    /* Configure systemclock */
    APP_SystemClockConfig();

    /* Enable SYSCFG and PWR clock. */
    LL_APB1_GRP2_EnableClock(LL_APB1_GRP2_PERIPH_SYSCFG);
    LL_APB1_GRP1_EnableClock(LL_APB1_GRP1_PERIPH_PWR);
    LL_IOP_GRP1_EnableClock(LL_IOP_GRP1_PERIPH_GPIOA);
    LL_IOP_GRP1_EnableClock(LL_IOP_GRP1_PERIPH_GPIOB);
    LL_IOP_GRP1_EnableClock(LL_IOP_GRP1_PERIPH_GPIOC);

    // Initialize SysTick interrupt
    Sys_Tick_Interrupt_Init();
    // Initialize GPIO
    APP_GPIOConfig();
    // Initialize USART1
    APP_ConfigUsart(USART1);
    // Enable USART1 receive interrupt on the PA3 single-wire bus
    LL_USART_EnableIT_RXNE(USART1);
    // Enable USART1 error interrupt
    LL_USART_EnableIT_ERROR(USART1);
    // Initialize independent watchdog
    APP_IwdgConfig();

    /* Infinite loop. */
    while (1) {
        APP_SdCardDetect();
        APP_LoraReset();
        APP_ProtocolProcess();
        APP_UsartProcess();
        if ((boot_jump_pending != 0U) &&
            (APP_UsartResponseComplete() != 0U)) {
            APP_JumpToBoot();
        }
        LL_IWDG_ReloadCounter(IWDG);
    }
}

uint8_t APP_BootRequest(void)
{
    const uint32_t boot_msp = *(const uint32_t *)APP_BOOT_ADDR;
    const uint32_t boot_reset = *(const uint32_t *)(APP_BOOT_ADDR + 4U);

    if ((boot_msp < SRAM_BASE) || (boot_msp > (SRAM_END + 1U)) ||
        ((boot_msp & 0x03U) != 0U) ||
        ((boot_reset & 1U) == 0U) ||
        ((boot_reset & ~1U) < APP_BOOT_ADDR) ||
        ((boot_reset & ~1U) >= (APP_BOOT_ADDR + APP_BOOT_SIZE))) {
        return 0U;
    }

    boot_jump_pending = 1U;
    return 1U;
}

static void APP_JumpToBoot(void)
{
    const uint32_t boot_msp = *(const uint32_t *)APP_BOOT_ADDR;
    const uint32_t boot_reset = *(const uint32_t *)(APP_BOOT_ADDR + 4U);
    LL_GPIO_InitTypeDef gpio = {0};

    __disable_irq();

    /* Leave all switched supplies off and release LoRa reset. */
    APP_ControlOutputsSet(0U);
    LL_GPIO_SetOutputPin(LORA_RST_GPIO_PORT, LORA_RST_GPIO_PIN);
    lora_reset_flag = LORA_RESET_IDLE;

    /* Return the shared PA3 line to input before resetting USART1. */
    gpio.Pin = UART_TX_PIN;
    gpio.Mode = LL_GPIO_MODE_INPUT;
    gpio.Pull = LL_GPIO_PULL_UP;
    LL_GPIO_Init(UART_PORT, &gpio);
    USART1->CR1 = 0U;
    USART1->CR3 = 0U;
    LL_APB1_GRP2_ForceReset(LL_APB1_GRP2_PERIPH_USART1);
    LL_APB1_GRP2_ReleaseReset(LL_APB1_GRP2_PERIPH_USART1);

    SysTick->CTRL = 0U;
    SysTick->LOAD = 0U;
    SysTick->VAL = 0U;
    NVIC->ICER[0] = 0xFFFFFFFFU;
    NVIC->ICPR[0] = 0xFFFFFFFFU;
    SCB->ICSR = SCB_ICSR_PENDSTCLR_Msk | SCB_ICSR_PENDSVCLR_Msk;

    /* IAP reconfigures the AHB prescaler during its own clock initialization. */
    LL_IWDG_ReloadCounter(IWDG);
    SCB->VTOR = APP_BOOT_ADDR;
    __DSB();
    __ISB();
    __set_MSP(boot_msp);
    __enable_irq();
    ((void (*)(void))boot_reset)();

    while (1) {
    }
}

/**
  * @brief  Configure system clock to 3 MHz.
  * @param  None
  * @retval None
  */
static void APP_SystemClockConfig(void)
{
    /* Enable HSI. */
    LL_RCC_HSI_Enable();
    while (LL_RCC_HSI_IsReady() != 1U) {
    }

    /* Set AHB prescaler: HCLK = 24 MHz / 8 = 3 MHz. */
    LL_RCC_SetAHBPrescaler(LL_RCC_SYSCLK_DIV_8);

    /* Select HSISYS as system clock source. */
    LL_RCC_SetSysClkSource(LL_RCC_SYS_CLKSOURCE_HSISYS);
    while (LL_RCC_GetSysClkSource() != LL_RCC_SYS_CLKSOURCE_STATUS_HSISYS) {
    }

    /* Set APB prescaler: PCLK = HCLK = 3 MHz. */
    LL_RCC_SetAPB1Prescaler(LL_RCC_APB1_DIV_1);
    LL_Init1msTick(3000000U);

    /* Update the SystemCoreClock global variable. */
    LL_SetSystemCoreClock(3000000U);
}

/**
  * @brief  Error handling function.
  * @param  None
  * @retval None
  */
void APP_ErrorHandler(void)
{
    /* Infinite loop. */
    while (1) {
    }
}

#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the source file and line where an assert error occurred.
  * @param  file Pointer to the source file name
  * @param  line Assert error line number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
    (void)file;
    (void)line;

    /* Infinite loop. */
    while (1) {
    }
}
#endif /* USE_FULL_ASSERT */

/************************ (C) COPYRIGHT Puya *****END OF FILE******************/
