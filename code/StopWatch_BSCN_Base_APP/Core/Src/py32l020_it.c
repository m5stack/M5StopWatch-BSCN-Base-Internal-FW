/**
  ******************************************************************************
  * @file    py32l020_it.c
  * @author  MCU Application Team
  * @brief   Interrupt Service Routines.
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
#include "py32l020_it.h"
#include "protocol.h"
#include "py32l020_ll_usart.h"
#include "sys_timer.h"
#include "uart.h"

/* Private includes ----------------------------------------------------------*/
/* Private typedef -----------------------------------------------------------*/
/* Private define ------------------------------------------------------------*/
/* Private macro -------------------------------------------------------------*/
/* Private variables ---------------------------------------------------------*/
/* Private function prototypes -----------------------------------------------*/
/* Private user code ---------------------------------------------------------*/
/* External variables --------------------------------------------------------*/

/******************************************************************************/
/*           Cortex-M0+ Processor Interruption and Exception Handlers         */
/******************************************************************************/
/**
  * @brief This function handles Non maskable interrupt.
  */
void NMI_Handler(void)
{
}

/**
  * @brief This function handles Hard fault interrupt.
  */
void HardFault_Handler(void)
{
    while (1) {
    }
}

/**
  * @brief This function handles System service call via SWI instruction.
  */
void SVC_Handler(void)
{
}

/**
  * @brief This function handles Pendable request for system service.
  */
void PendSV_Handler(void)
{
}

/**
  * @brief This function handles System tick timer.
  */
void SysTick_Handler(void)
{
    ++SysTick_counter;
}

/******************************************************************************/
/* PY32L020 Peripheral Interrupt Handlers                                     */
/* Add here the Interrupt Handlers for the used peripherals.                  */
/* For the available peripheral interrupt handler names,                      */
/* please refer to the startup file.                                          */
/******************************************************************************/

/**
  * @brief This function handles USART1 receive, transmit and error interrupts.
  */
void USART1_IRQHandler(void)
{
    const uint32_t status = USART1->SR;
    const uint32_t error_flags = USART_SR_ORE | USART_SR_FE |
                                 USART_SR_NE | USART_SR_PE;

    if ((status & error_flags) != 0U) {
        /* Read DR after SR to clear all receive error flags. */
        const uint32_t receiving = LL_USART_IsEnabledIT_RXNE(USART1);
        (void)USART1->DR;
        /* Keep a complete frame intact until the main loop processes it. */
        if (receiving != 0U) {
            APP_ProtocolRxReset();
        }
    } else if ((status & USART_SR_RXNE) != 0U) {
        const uint8_t data = LL_USART_ReceiveData8(USART1);
        if (APP_ProtocolRxByte(data) != 0U) {
            /* A complete 4-byte frame is now handled by the main loop. */
            LL_USART_DisableIT_RXNE(USART1);
        }
    }

    APP_UsartTxIrqHandler();
}

/************************ (C) COPYRIGHT Puya *****END OF FILE******************/
