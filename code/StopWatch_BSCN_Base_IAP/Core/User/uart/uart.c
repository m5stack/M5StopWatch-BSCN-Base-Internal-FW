#include "uart.h"

#include <stddef.h>

uint8_t APP_UsartRxPacket[IAP_RX_PACKET_MAX_SIZE];
volatile uint16_t APP_UsartRxPacketLength = 0U;

static uint16_t s_rx_index;
static uint16_t s_rx_expected_size;
static volatile uint8_t s_frame_mode;

/* Reset the ISR packet parser / 复位中断接收组包状态. */
static void reset_parser(void)
{
    s_rx_index = 0U;
    s_rx_expected_size = 0U;
}

/* Parse one byte and publish one complete packet / 解析单字节并发布完整数据包. */
static void parse_rx_byte(uint8_t byte)
{
    if (APP_UsartRxPacketLength != 0U) {
        return;
    }
    if (s_frame_mode == 0U) {
        if (byte == IAP_ENABLE_COMMAND) {
            APP_UsartRxPacket[0] = byte;
            __DMB();
            APP_UsartRxPacketLength = 1U;
        }
        return;
    }
    if (s_rx_index == 0U) {
        if (byte == IAP_ENABLE_COMMAND) {
            APP_UsartRxPacket[0] = byte;
            __DMB();
            APP_UsartRxPacketLength = 1U;
        } else if (byte == IAP_FRAME_HEADER) {
            APP_UsartRxPacket[0] = byte;
            s_rx_index = 1U;
        }
        return;
    }
    if (s_rx_index == 1U) {
        if (byte == IAP_FRAME_HEADER) {
            return;
        }
        if (byte == IAP_TYPE_START) {
            s_rx_expected_size = IAP_START_FRAME_SIZE;
        } else if ((byte == IAP_TYPE_DATA) || (byte == IAP_TYPE_END)) {
            s_rx_expected_size = IAP_DATA_FRAME_SIZE;
        } else {
            reset_parser();
            return;
        }
    }
    APP_UsartRxPacket[s_rx_index++] = byte;
    if (s_rx_index == s_rx_expected_size) {
        __DMB();
        APP_UsartRxPacketLength = s_rx_expected_size;
        reset_parser();
    }
}

void APP_ConfigUsart(USART_TypeDef *USARTx)
{
    /* Fixed hardware setup: PA3, AF1, open-drain pull-up, 24 MHz/115200. */
    /* 固定硬件配置：PA3、AF1、开漏上拉，24 MHz 时钟下波特率 115200。 */
    RCC->IOPENR |= RCC_IOPENR_GPIOAEN;
    RCC->APBENR2 |= RCC_APBENR2_USART1EN;

    UART_PORT->MODER = (UART_PORT->MODER & ~GPIO_MODER_MODE3_Msk) |
                       GPIO_MODER_MODE3_1;
    UART_PORT->OTYPER |= GPIO_OTYPER_OT3;
    UART_PORT->OSPEEDR = (UART_PORT->OSPEEDR & ~GPIO_OSPEEDR_OSPEED3_Msk) |
                         GPIO_OSPEEDR_OSPEED3;
    UART_PORT->PUPDR = (UART_PORT->PUPDR & ~GPIO_PUPDR_PUPD3_Msk) |
                      GPIO_PUPDR_PUPD3_0;
    UART_PORT->AFR[0] = (UART_PORT->AFR[0] & ~GPIO_AFRL_AFSEL3_Msk) |
                       GPIO_AFRL_AFSEL3_0;

    USARTx->CR1 = USART_CR1_RE;
    USARTx->CR2 = 0U;
    USARTx->CR3 = USART_CR3_HDSEL;
    USARTx->BRR = 208U; /* 24,000,000 / 115,200, oversampling by 16. */
    USARTx->CR1 |= USART_CR1_UE;

    NVIC_SetPriority(USART1_IRQn, 1U);
    NVIC_EnableIRQ(USART1_IRQn);
    reset_parser();
    APP_UsartRxPacketLength = 0U;
}

void APP_UsartSetFrameMode(uint8_t enabled)
{
    const uint32_t primask = __get_PRIMASK();
    __disable_irq();
    /* Change parser mode atomically with the ISR / 在中断保护下切换解析模式. */
    s_frame_mode = (enabled != 0U) ? 1U : 0U;
    reset_parser();
    __set_PRIMASK(primask);
}

uint8_t APP_UsartTakePacket(uint8_t *data, uint16_t capacity, uint16_t *length)
{
    uint16_t index;
    const uint32_t primask = __get_PRIMASK();

    if ((data == NULL) || (length == NULL)) {
        return 0U;
    }
    __disable_irq();
    if ((APP_UsartRxPacketLength == 0U) ||
        (APP_UsartRxPacketLength > capacity)) {
        __set_PRIMASK(primask);
        return 0U;
    }
    *length = APP_UsartRxPacketLength;
    for (index = 0U; index < *length; index++) {
        data[index] = APP_UsartRxPacket[index];
    }
    APP_UsartRxPacketLength = 0U;
    reset_parser();
    __set_PRIMASK(primask);
    return 1U;
}

void APP_UsartSend(const uint8_t *data, uint16_t length)
{
    uint16_t index;

    if ((data == NULL) || (length == 0U)) {
        return;
    }
    /* Switch the half-duplex line to transmit, then restore receive mode. */
    /* 半双工线路切换到发送，完成后恢复接收模式。 */
    USART1->CR1 &= ~USART_CR1_RXNEIE;
    USART1->CR1 = (USART1->CR1 & ~(USART_CR1_RE | USART_CR1_TE)) |
                  USART_CR1_TE;
    for (index = 0U; index < length; index++) {
        while ((USART1->SR & USART_SR_TXE) == 0U) {
        }
        USART1->DR = data[index];
    }
    while ((USART1->SR & USART_SR_TC) == 0U) {
    }
    USART1->CR1 = (USART1->CR1 & ~(USART_CR1_RE | USART_CR1_TE)) |
                  USART_CR1_RE | USART_CR1_RXNEIE;
}

/** Handle USART1 RX and error interrupts / 处理 USART1 接收及错误中断. */
void USART1_IRQHandler(void)
{
    const uint32_t status = USART1->SR;
    const uint32_t error_flags = USART_SR_ORE | USART_SR_FE |
                                 USART_SR_NE | USART_SR_PE;

    if ((status & error_flags) != 0U) {
        (void)USART1->DR;
        reset_parser();
    } else if ((status & USART_SR_RXNE) != 0U) {
        parse_rx_byte((uint8_t)USART1->DR);
    }
}
