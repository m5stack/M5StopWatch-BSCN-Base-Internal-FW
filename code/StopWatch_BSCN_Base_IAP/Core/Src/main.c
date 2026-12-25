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

#include "iap_task.h"
#include "py32l020_ll_crc.h"
#include "py32l020_ll_iwdg.h"
#include "sys_timer.h"
#include "uart.h"

#define APP_IWDG_PRESCALER LL_IWDG_PRESCALER_32
#define APP_IWDG_RELOAD    3072U

/* Private define ------------------------------------------------------------*/
/* Private variables ---------------------------------------------------------*/
/* Private user code ---------------------------------------------------------*/
/* Private macro -------------------------------------------------------------*/
/* Private function prototypes -----------------------------------------------*/
static void APP_SystemClockConfig(void);
/**
  * @brief  Application Entry Function.
  * @param  None
  * @retval int
  */
int main(void)
{
    /* Configure system clock / 配置系统时钟. */
    APP_SystemClockConfig();

    /* Enable and reset hardware CRC / 开启并复位硬件 CRC. */
    LL_AHB1_GRP1_EnableClock(LL_AHB1_GRP1_PERIPH_CRC);
    LL_CRC_ResetCRCCalculationUnit(CRC);

    Sys_Tick_Interrupt_Init();

    /* Initialize USART1 on PA3 / 初始化 PA3 上的 USART1. */
    APP_ConfigUsart(USART1);
    USART1->CR1 |= USART_CR1_RXNEIE;
    USART1->CR3 |= USART_CR3_EIE;
    APP_IapInit();

    /* Run IAP and keep the inherited APP watchdog alive. */
    /* 运行 IAP 状态机，并维持 APP 已启动的看门狗。 */
    while (1) {
        /* Feed only when the inherited APP watchdog configuration matches. */
        /* 仅当继承的 APP 看门狗配置一致时喂狗。 */
        if ((LL_IWDG_IsReady(IWDG) != 0U) &&
            (LL_IWDG_GetPrescaler(IWDG) == APP_IWDG_PRESCALER) &&
            (LL_IWDG_GetReloadCounter(IWDG) == APP_IWDG_RELOAD)) {
            LL_IWDG_ReloadCounter(IWDG);
        }
        APP_IapTask();
    }
}

/**
  * @brief  Configure system clock to 24 MHz / 配置系统时钟为 24 MHz.
  * @param  None
  * @retval None
  */
static void APP_SystemClockConfig(void)
{
    /* Enable HSI. */
    LL_RCC_HSI_Enable();
    while (LL_RCC_HSI_IsReady() != 1U) {
    }

    /* Set AHB prescaler: HCLK = 24 MHz. */
    LL_RCC_SetAHBPrescaler(LL_RCC_SYSCLK_DIV_1);

    /* Select HSISYS as system clock source. */
    LL_RCC_SetSysClkSource(LL_RCC_SYS_CLKSOURCE_HSISYS);
    while (LL_RCC_GetSysClkSource() != LL_RCC_SYS_CLKSOURCE_STATUS_HSISYS) {
    }

    /* Set APB prescaler: PCLK = HCLK = 24 MHz. */
    LL_RCC_SetAPB1Prescaler(LL_RCC_APB1_DIV_1);
    /* Keep the CMSIS clock value in sync without the LL utility wrapper. */
    /* 不使用 LL 工具封装，直接同步 CMSIS 时钟变量。 */
    SystemCoreClock = 24000000U;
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
