#ifndef __PROTOCOL_H__
#define __PROTOCOL_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"

#define APP_PROTOCOL_HEAD              0xA5U
#define APP_PROTOCOL_RESPONSE_HEAD     0x5AU
#define APP_PROTOCOL_FRAME_SIZE        4U
#define APP_PROTOCOL_CMD_FIRST         0x01U
#define APP_PROTOCOL_CMD_COUNT         8U
#define APP_PROTOCOL_CMD_UID           0xE0U
#define APP_PROTOCOL_CMD_BOOT          0xFEU
#define APP_PROTOCOL_UID_SIZE          12U
#define APP_PROTOCOL_UID_RESPONSE_SIZE (APP_PROTOCOL_UID_SIZE + 4U)
#define APP_PROTOCOL_CMD_VERSION       0xFFU
#define APP_PROTOCOL_VERSION           0x01U

#define APP_PROTOCOL_RESULT_OK        0x00U
#define APP_PROTOCOL_RESULT_BAD_DATA  0x01U
#define APP_PROTOCOL_RESULT_BAD_CMD   0x02U
#define APP_PROTOCOL_RESULT_LORA_BUSY 0x03U

uint8_t APP_ProtocolRxByte(uint8_t data);
void APP_ProtocolProcess(void);
void APP_ProtocolRxReset(void);

#ifdef __cplusplus
}
#endif

#endif /* __PROTOCOL_H__ */
