#include "uart.h"

#include "protocol.h"
#include "py32l020_ll_usart.h"

static volatile uint8_t uart_tx_frame[APP_PROTOCOL_UID_RESPONSE_SIZE] = {0U};
static volatile uint8_t uart_tx_index                                 = 0U;
static volatile uint8_t uart_tx_length                                = 0U;
static volatile uint8_t uart_reply_pending                            = 0U;
static volatile uint8_t uart_response_complete                        = 0U;

static void APP_UsartQueueResponse(uint8_t length)
{
    uart_tx_index          = 0U;
    uart_tx_length         = length;
    uart_response_complete = 0U;

    /* Release PA3 while the host finishes its final stop bit. */
    LL_USART_SetTransferDirection(USART1, LL_USART_DIRECTION_NONE);
    uart_reply_pending = 1U;
}

void APP_ConfigUsart(USART_TypeDef *USARTx)
{
    LL_GPIO_InitTypeDef GPIO_InitStruct   = {0};
    LL_USART_InitTypeDef USART_InitStruct = {0};
    /* Enable GPIOA clock for USART1 single-wire pin PA3 */
    LL_IOP_GRP1_EnableClock(LL_IOP_GRP1_PERIPH_GPIOA);
    /* Enable USART1 clock */
    LL_APB1_GRP2_EnableClock(LL_APB1_GRP2_PERIPH_USART1);

    /* Configure USART1 TX pin for single-wire half-duplex communication */
    GPIO_InitStruct.Pin = UART_TX_PIN;
    /* Select alternate mode */
    GPIO_InitStruct.Mode = LL_GPIO_MODE_ALTERNATE;
    /* Set output speed */
    GPIO_InitStruct.Speed = LL_GPIO_SPEED_FREQ_VERY_HIGH;
    /* Release the shared line when the USART is not transmitting */
    GPIO_InitStruct.OutputType = LL_GPIO_OUTPUT_OPENDRAIN;
    /* Keep the line high while idle */
    GPIO_InitStruct.Pull = LL_GPIO_PULL_UP;
    /* Set alternate function to USART1 function  */
    GPIO_InitStruct.Alternate = LL_GPIO_AF1_USART1;
    /* Initialize GPIOA */
    LL_GPIO_Init(UART_PORT, &GPIO_InitStruct);

    /* Set USART1 interrupt priority  */
    NVIC_SetPriority(USART1_IRQn, 1);
    /* Enable USART1 interrupt request */
    NVIC_EnableIRQ(USART1_IRQn);

    /* Set USART feature */
    /* Set baud rate */
    USART_InitStruct.BaudRate = 115200;
    /* set word length to 8 bits: Start bit, 8 data bits, n stop bits */
    USART_InitStruct.DataWidth = LL_USART_DATAWIDTH_8B;
    /* 1 stop bit */
    USART_InitStruct.StopBits = LL_USART_STOPBITS_1;
    /* Parity control disabled  */
    USART_InitStruct.Parity              = LL_USART_PARITY_NONE;
    USART_InitStruct.TransferDirection   = LL_USART_DIRECTION_RX;
    USART_InitStruct.HardwareFlowControl = LL_USART_HWCONTROL_NONE;
    USART_InitStruct.OverSampling        = LL_USART_OVERSAMPLING_16;
    /* Initialize USART */
    LL_USART_Init(USARTx, &USART_InitStruct);

    /* Connect the receiver internally to the PA3 TX pin */
    LL_USART_ConfigHalfDuplexMode(USARTx);

    /*Enable USART */
    LL_USART_Enable(USARTx);
}

void APP_UsartSendResponse(uint8_t cmd, uint8_t result)
{
    uart_tx_frame[0] = APP_PROTOCOL_RESPONSE_HEAD;
    uart_tx_frame[1] = cmd;
    uart_tx_frame[2] = result;
    uart_tx_frame[3] = (uint8_t)(cmd + result);
    APP_UsartQueueResponse(APP_PROTOCOL_FRAME_SIZE);
}

void APP_UsartSendUidResponse(const uint8_t uid[APP_PROTOCOL_UID_SIZE])
{
    uint8_t sum = APP_PROTOCOL_CMD_UID + APP_PROTOCOL_RESULT_OK;

    uart_tx_frame[0] = APP_PROTOCOL_RESPONSE_HEAD;
    uart_tx_frame[1] = APP_PROTOCOL_CMD_UID;
    uart_tx_frame[2] = APP_PROTOCOL_RESULT_OK;
    for (uint8_t index = 0U; index < APP_PROTOCOL_UID_SIZE; ++index) {
        uart_tx_frame[index + 3U] = uid[index];
        sum                       = (uint8_t)(sum + uid[index]);
    }
    uart_tx_frame[APP_PROTOCOL_UID_RESPONSE_SIZE - 1U] = sum;
    APP_UsartQueueResponse(APP_PROTOCOL_UID_RESPONSE_SIZE);
}

void APP_UsartProcess(void)
{
    if (uart_reply_pending == 0U) {
        return;
    }

    uart_reply_pending = 0U;
    LL_USART_SetTransferDirection(USART1, LL_USART_DIRECTION_TX);
    LL_USART_ClearFlag_TC(USART1);
    LL_USART_EnableIT_TXE(USART1);
}

void APP_UsartResumeReceive(void)
{
    LL_USART_DisableIT_TXE(USART1);
    LL_USART_DisableIT_TC(USART1);
    LL_USART_SetTransferDirection(USART1, LL_USART_DIRECTION_RX);
    LL_USART_EnableIT_RXNE(USART1);
}

void APP_UsartTxIrqHandler(void)
{
    if ((LL_USART_IsEnabledIT_TXE(USART1) != 0U) && (LL_USART_IsActiveFlag_TXE(USART1) != 0U)) {
        LL_USART_TransmitData8(USART1, uart_tx_frame[uart_tx_index++]);
        if (uart_tx_index == uart_tx_length) {
            LL_USART_DisableIT_TXE(USART1);
            LL_USART_EnableIT_TC(USART1);
        }
        return;
    }

    if ((LL_USART_IsEnabledIT_TC(USART1) != 0U) && (LL_USART_IsActiveFlag_TC(USART1) != 0U)) {
        LL_USART_DisableIT_TC(USART1);
        APP_UsartResumeReceive();
        uart_response_complete = 1U;
    }
}

uint8_t APP_UsartResponseComplete(void)
{
    return uart_response_complete;
}
