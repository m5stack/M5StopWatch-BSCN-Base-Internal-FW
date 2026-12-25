#ifndef __IAP_TASK_H__
#define __IAP_TASK_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"

/* APP and optional user-data layout / APP 及可选用户区布局. */
#define IAP_APP_ADDR             (0x08001000U)
#define IAP_APP_LENGTH           (18U * 1024U)
#define IAP_APP_ADDR_MAX         (IAP_APP_ADDR + IAP_APP_LENGTH)
#define IAP_FW_CRC_ADDR          (IAP_APP_ADDR_MAX - 4U)
#define IAP_USER_LENGTH          (2U * 1024U)
#define IAP_WRITE_ADDR_MAX       (IAP_APP_ADDR_MAX + IAP_USER_LENGTH)
#define IAP_APP_LAST_PAGE_ADDR   (IAP_APP_ADDR_MAX - IAP_PAGE_SIZE)
#define IAP_USER_LAST_PAGE_ADDR  (IAP_WRITE_ADDR_MAX - IAP_PAGE_SIZE)

/* Protocol markers and packet types / 协议标识与数据包类型. */
#define IAP_ENABLE_COMMAND       (0x99U)
#define IAP_FRAME_HEADER         (0xAAU)
#define IAP_FRAME_TAIL           (0x55U)
#define IAP_TYPE_START           (0x10U)
#define IAP_TYPE_DATA            (0x01U)
#define IAP_TYPE_END             (0x02U)
#define IAP_TARGET_SINGLE_APP    (0x00U)

#define IAP_PAGE_SIZE            FLASH_PAGE_SIZE
#define IAP_DATA_PAYLOAD_SIZE    IAP_PAGE_SIZE
#define IAP_START_FRAME_SIZE     (8U)
#define IAP_DATA_FRAME_SIZE      (6U + IAP_DATA_PAYLOAD_SIZE + 4U + 1U)
#define IAP_RX_PACKET_MAX_SIZE   IAP_DATA_FRAME_SIZE

#define IAP_WAIT_ENABLE_MS       (300U)
#define IAP_TRANSFER_TIMEOUT_MS  (30000U)

/* IAP state machine states / IAP 状态机状态. */
typedef enum {
    IAP_STATE_WAIT_ENABLE = 0,
    IAP_STATE_WAIT_START,
    IAP_STATE_RECEIVING,
} iap_state_t;

/* Response codes returned to the host / 返回给主机的响应码. */
typedef enum {
    IAP_RES_OK            = 0x00,
    IAP_RES_CMD_FAIL      = 0x01,
    IAP_RES_PKT_HEADER    = 0x02,
    IAP_RES_PKT_TAIL      = 0x03,
    IAP_RES_ADDR_LOGIC    = 0x04,
    IAP_RES_VERIFY_CRC    = 0x05,
    IAP_RES_FLASH_ERR     = 0x06,
    IAP_RES_PARAM_INVALID = 0x07,
} iap_status_t;

/** Initialize the IAP state machine / 初始化 IAP 状态机. */
void APP_IapInit(void);

/** Execute one non-blocking IAP polling step / 执行一次非阻塞 IAP 轮询. */
void APP_IapTask(void);

#ifdef __cplusplus
}
#endif

#endif /* __IAP_TASK_H__ */
