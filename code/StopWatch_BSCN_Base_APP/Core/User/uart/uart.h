#ifndef __UART_H__
#define __UART_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"

#define UART_PORT   GPIOA
#define UART_TX_PIN LL_GPIO_PIN_3

void APP_ConfigUsart(USART_TypeDef *USARTx);
void APP_UsartSendResponse(uint8_t cmd, uint8_t result);
void APP_UsartSendUidResponse(const uint8_t *uid);
void APP_UsartProcess(void);
void APP_UsartResumeReceive(void);
void APP_UsartTxIrqHandler(void);
uint8_t APP_UsartResponseComplete(void);

#ifdef __cplusplus
}
#endif

#endif /* __UART_H__ */
