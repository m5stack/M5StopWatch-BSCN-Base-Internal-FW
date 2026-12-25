#include "protocol.h"

#include <stdint.h>

#include "gpio.h"
#include "uart.h"

typedef uint8_t (*APP_ProtocolHandler)(uint8_t data);

static volatile uint8_t protocol_rx_frame[APP_PROTOCOL_FRAME_SIZE] = {0U};
static volatile uint8_t protocol_rx_count                          = 0U;
static volatile uint8_t protocol_rx_frame_ready                    = 0U;

static uint8_t APP_HandleSenPower(uint8_t data);
static uint8_t APP_HandleLoraSwitch(uint8_t data);
static uint8_t APP_HandleLoraPower(uint8_t data);
static uint8_t APP_HandleTfPower(uint8_t data);
static uint8_t APP_HandleSetAll(uint8_t data);
static uint8_t APP_HandleLoraReset(uint8_t data);
static uint8_t APP_HandleSdStatus(uint8_t data);
static uint8_t APP_HandlePowerStatus(uint8_t data);

static const APP_ProtocolHandler protocol_handlers[APP_PROTOCOL_CMD_COUNT] = {
    APP_HandleSenPower, APP_HandleLoraSwitch, APP_HandleLoraPower, APP_HandleTfPower,
    APP_HandleSetAll,   APP_HandleLoraReset,  APP_HandleSdStatus,  APP_HandlePowerStatus,
};

uint8_t APP_ProtocolRxByte(uint8_t data)
{
    /* RXNE interrupt only frames bytes; protocol work runs in the main loop. */
    if (protocol_rx_frame_ready != 0U) {
        return 0U;
    }

    if (protocol_rx_count == 0U) {
        if (data != APP_PROTOCOL_HEAD) {
            return 0U;
        }
    }

    protocol_rx_frame[protocol_rx_count++] = data;

    if (protocol_rx_count == APP_PROTOCOL_FRAME_SIZE) {
        protocol_rx_frame_ready = 1U;
        return 1U;
    }

    return 0U;
}

void APP_ProtocolProcess(void)
{
    uint8_t frame[APP_PROTOCOL_FRAME_SIZE];
    uint8_t frame_count;
    uint8_t result;
    uint8_t handler_index;

    if (protocol_rx_frame_ready == 0U) {
        return;
    }

    frame_count = protocol_rx_count;
    for (uint8_t index = 0U; index < APP_PROTOCOL_FRAME_SIZE; ++index) {
        frame[index] = protocol_rx_frame[index];
    }
    protocol_rx_count       = 0U;
    protocol_rx_frame_ready = 0U;

    if ((frame_count != APP_PROTOCOL_FRAME_SIZE) || (frame[0] != APP_PROTOCOL_HEAD)) {
        APP_UsartResumeReceive();
        return;
    }

    if ((uint8_t)(frame[1] + frame[2]) != frame[3]) {
        APP_UsartResumeReceive();
        return;
    }

    if (frame[1] == APP_PROTOCOL_CMD_UID) {
        if (frame[2] != 0U) {
            APP_UsartSendResponse(frame[1], APP_PROTOCOL_RESULT_BAD_DATA);
        } else {
            uint8_t uid_bytes[APP_PROTOCOL_UID_SIZE];

            for (uint8_t word_index = 0U; word_index < 3U; ++word_index) {
                const uint32_t word = *(const volatile uint32_t *)(UID_BASE + (word_index * 4U));

                for (uint8_t byte_index = 0U; byte_index < 4U; ++byte_index) {
                    uid_bytes[(word_index * 4U) + byte_index] = (uint8_t)(word >> (byte_index * 8U));
                }
            }
            APP_UsartSendUidResponse(uid_bytes);
        }
        return;
    }

    if (frame[1] == APP_PROTOCOL_CMD_VERSION) {
        result = (frame[2] == 0U) ? APP_PROTOCOL_VERSION : APP_PROTOCOL_RESULT_BAD_DATA;
        APP_UsartSendResponse(frame[1], result);
        return;
    }

    if (frame[1] == APP_PROTOCOL_CMD_BOOT) {
        result = (frame[2] == 0U) ? (APP_BootRequest() != 0U ? APP_PROTOCOL_RESULT_OK : APP_PROTOCOL_RESULT_BAD_CMD)
                                  : APP_PROTOCOL_RESULT_BAD_DATA;
        APP_UsartSendResponse(frame[1], result);
        return;
    }

    handler_index = (uint8_t)(frame[1] - APP_PROTOCOL_CMD_FIRST);
    result        = (handler_index < APP_PROTOCOL_CMD_COUNT) ? protocol_handlers[handler_index](frame[2])
                                                             : APP_PROTOCOL_RESULT_BAD_CMD;
    APP_UsartSendResponse(frame[1], result);
}

void APP_ProtocolRxReset(void)
{
    protocol_rx_count       = 0U;
    protocol_rx_frame_ready = 0U;
}

static uint8_t APP_HandleSenPower(uint8_t data)
{
    if (data > 1U) {
        return APP_PROTOCOL_RESULT_BAD_DATA;
    }
    APP_SenPowerSet(data);
    return APP_PROTOCOL_RESULT_OK;
}

static uint8_t APP_HandleLoraSwitch(uint8_t data)
{
    if (data > 1U) {
        return APP_PROTOCOL_RESULT_BAD_DATA;
    }
    APP_LoraSwitchSet(data);
    return APP_PROTOCOL_RESULT_OK;
}

static uint8_t APP_HandleLoraPower(uint8_t data)
{
    if (data > 1U) {
        return APP_PROTOCOL_RESULT_BAD_DATA;
    }
    APP_LoraPowerSet(data);
    return APP_PROTOCOL_RESULT_OK;
}

static uint8_t APP_HandleTfPower(uint8_t data)
{
    if (data > 1U) {
        return APP_PROTOCOL_RESULT_BAD_DATA;
    }
    APP_TfPowerSet(data);
    return APP_PROTOCOL_RESULT_OK;
}

static uint8_t APP_HandleSetAll(uint8_t data)
{
    if ((data & 0xF0U) != 0U) {
        return APP_PROTOCOL_RESULT_BAD_DATA;
    }
    APP_ControlOutputsSet(data);
    return APP_PROTOCOL_RESULT_OK;
}

static uint8_t APP_HandleLoraReset(uint8_t data)
{
    if (data != 1U) {
        return APP_PROTOCOL_RESULT_BAD_DATA;
    }
    if (lora_reset_flag != LORA_RESET_IDLE) {
        return APP_PROTOCOL_RESULT_LORA_BUSY;
    }
    lora_reset_flag = LORA_RESET_REQUEST;
    return APP_PROTOCOL_RESULT_OK;
}

static uint8_t APP_HandleSdStatus(uint8_t data)
{
    if (data != 0U) {
        return APP_PROTOCOL_RESULT_BAD_DATA;
    }

    /* For CMD 0x07, RESULT is the SD card status rather than an execution code. */
    return sd_card_inserted;
}

static uint8_t APP_HandlePowerStatus(uint8_t data)
{
    if (data != 0U) {
        return APP_PROTOCOL_RESULT_BAD_DATA;
    }

    /* For CMD 0x08, RESULT is the four-channel logical power mask. */
    return APP_ControlOutputsGet();
}
