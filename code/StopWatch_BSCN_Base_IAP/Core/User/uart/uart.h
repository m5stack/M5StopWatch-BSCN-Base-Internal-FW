#ifndef __UART_H__
#define __UART_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"
#include "iap_task.h"

#define UART_PORT   GPIOA /* USART1 half-duplex pin / USART1 半双工引脚 */

extern uint8_t APP_UsartRxPacket[IAP_RX_PACKET_MAX_SIZE];
extern volatile uint16_t APP_UsartRxPacketLength;

/** Configure USART1 at 115200 8N1 / 配置 USART1 为 115200 8N1. */
void APP_ConfigUsart(USART_TypeDef *USARTx);

/** Enable or disable framed packet parsing / 开启或关闭帧解析. */
void APP_UsartSetFrameMode(uint8_t enabled);

/** Take the pending packet from the ISR buffer / 取出中断接收缓冲区中的数据包. */
uint8_t APP_UsartTakePacket(uint8_t *data, uint16_t capacity, uint16_t *length);

/** Send bytes in half-duplex mode / 以半双工模式发送数据. */
void APP_UsartSend(const uint8_t *data, uint16_t length);

#ifdef __cplusplus
}
#endif

#endif /* __UART_H__ */
