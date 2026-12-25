#include "iap_task.h"

#include <stdint.h>

#include "py32l020_ll_crc.h"
#include "py32l020_ll_flash.h"
#include "sys_timer.h"
#include "uart.h"

static iap_state_t s_iap_state;
static uint32_t s_last_tick;
static uint32_t s_expected_addr;
static uint32_t s_page_buffer[IAP_PAGE_SIZE / sizeof(uint32_t)];

/* Decode a big-endian 32-bit field / 解析大端 32 位字段. */
static uint32_t read_be32(const uint8_t *data)
{
    return ((uint32_t)data[0] << 24U) | ((uint32_t)data[1] << 16U) |
           ((uint32_t)data[2] << 8U) | data[3];
}

/* Calculate CRC for a protocol payload / 计算协议数据的 CRC. */
static uint32_t iap_crc_bytes(const uint8_t *data, uint32_t length)
{
    uint32_t index = 0U;

    LL_CRC_ResetCRCCalculationUnit(CRC);
    while (index < length) {
        uint32_t word = 0U;
        uint32_t byte_index;

        for (byte_index = 0U; byte_index < 4U; byte_index++) {
            word <<= 8U;
            if (index < length) {
                word |= data[index++];
            }
        }
        LL_CRC_FeedData32(CRC, word);
    }
    return LL_CRC_ReadData32(CRC);
}

/* Calculate CRC for a flash image / 计算 Flash 镜像的 CRC. */
static uint32_t iap_crc_flash(uint32_t address, uint32_t length)
{
    const uint32_t *data = (const uint32_t *)address;
    uint32_t index;

    LL_CRC_ResetCRCCalculationUnit(CRC);
    for (index = 0U; index < (length / sizeof(uint32_t)); index++) {
        LL_CRC_FeedData32(CRC, __REV(data[index]));
    }
    return LL_CRC_ReadData32(CRC);
}

/* Validate APP vectors and image CRC / 校验 APP 向量表和镜像 CRC. */
static uint8_t iap_app_is_valid(void)
{
    const uint32_t app_msp = *(const uint32_t *)IAP_APP_ADDR;
    const uint32_t app_reset = *(const uint32_t *)(IAP_APP_ADDR + 4U);

    if ((app_msp < SRAM_BASE) || (app_msp > (SRAM_END + 1U)) ||
        ((app_msp & 0x03U) != 0U)) {
        return 0U;
    }
    if ((app_reset < IAP_APP_ADDR) || (app_reset >= IAP_APP_ADDR_MAX) ||
        ((app_reset & 1U) == 0U)) {
        return 0U;
    }
    return (iap_crc_flash(IAP_APP_ADDR, IAP_APP_LENGTH - 4U) ==
            *(const uint32_t *)IAP_FW_CRC_ADDR) ? 1U : 0U;
}

static void flash_clear_flags(void)
{
    LL_FLASH_ClearFlag_EOP(FLASH);
    LL_FLASH_ClearFlag_WRPERR(FLASH);
    LL_FLASH_ClearFlag_OPTVERR(FLASH);
}

/* Wait for the flash controller and check errors / 等待 Flash 控制器并检查错误. */
static uint8_t flash_wait(void)
{
    while (LL_FLASH_IsActiveFlag_BUSY(FLASH) != 0U) {
    }
    if ((LL_FLASH_IsActiveFlag_WRPERR(FLASH) != 0U) ||
        (LL_FLASH_IsActiveFlag_OPTVERR(FLASH) != 0U)) {
        return 0U;
    }
    if (LL_FLASH_IsActiveFlag_EOP(FLASH) != 0U) {
        LL_FLASH_ClearFlag_EOP(FLASH);
    }
    return 1U;
}

static uint8_t flash_page_is_erased(uint32_t address)
{
    const uint32_t *data = (const uint32_t *)address;
    uint32_t index;

    for (index = 0U; index < (IAP_PAGE_SIZE / sizeof(uint32_t)); index++) {
        if (data[index] != UINT32_MAX) {
            return 0U;
        }
    }
    return 1U;
}

static uint8_t flash_page_is_equal(uint32_t address, const uint8_t *data)
{
    const uint8_t *flash_data = (const uint8_t *)address;
    uint32_t index;

    for (index = 0U; index < IAP_PAGE_SIZE; index++) {
        if (flash_data[index] != data[index]) {
            return 0U;
        }
    }
    return 1U;
}

static uint8_t flash_begin(void)
{
    while (LL_FLASH_IsActiveFlag_BUSY(FLASH) != 0U) {
    }
    LL_FLASH_Unlock(FLASH);
    if (LL_FLASH_IsLocked(FLASH) != 0U) {
        return 0U;
    }
    LL_FLASH_TIMMING_SEQUENCE_CONFIG_24M();
    LL_FLASH_DisablePageErase(FLASH);
    LL_FLASH_DisablePageProgram(FLASH);
    flash_clear_flags();
    return 1U;
}

static void flash_end(void)
{
    LL_FLASH_DisablePageErase(FLASH);
    LL_FLASH_DisablePageProgram(FLASH);
    LL_FLASH_Lock(FLASH);
}

/* Erase and verify one Flash page / 擦除并校验一个 Flash 页. */
static uint8_t flash_erase_page(uint32_t address)
{
    uint8_t result;

    if (flash_begin() == 0U) {
        return 0U;
    }
    LL_FLASH_EnablePageErase(FLASH);
    LL_FLASH_SetEraseAddress(FLASH, address);
    result = flash_wait();
    LL_FLASH_DisablePageErase(FLASH);
    if ((result != 0U) && (flash_page_is_erased(address) == 0U)) {
        result = 0U;
    }
    flash_end();
    return result;
}

/* Erase, program, and verify one Flash page / 擦除、写入并校验一个 Flash 页. */
static uint8_t flash_write_page(uint32_t address, const uint8_t *data)
{
    uint8_t *page_bytes = (uint8_t *)s_page_buffer;
    uint32_t index;
    uint8_t result;

    for (index = 0U; index < IAP_PAGE_SIZE; index++) {
        page_bytes[index] = data[index];
    }
    if (flash_begin() == 0U) {
        return 0U;
    }
    LL_FLASH_EnablePageErase(FLASH);
    LL_FLASH_SetEraseAddress(FLASH, address);
    result = flash_wait();
    LL_FLASH_DisablePageErase(FLASH);
    if ((result != 0U) && (flash_page_is_erased(address) == 0U)) {
        result = 0U;
    }
    if (result != 0U) {
        flash_clear_flags();
        LL_FLASH_EnablePageProgram(FLASH);
        LL_FLASH_PageProgram(FLASH, address, s_page_buffer);
        result = flash_wait();
        LL_FLASH_DisablePageProgram(FLASH);
    }
    flash_end();
    if ((result != 0U) && (flash_page_is_equal(address, page_bytes) == 0U)) {
        result = 0U;
    }
    return result;
}

static uint8_t iap_page_address_is_valid(uint32_t address)
{
    if ((address < IAP_APP_ADDR) ||
        (address > (IAP_WRITE_ADDR_MAX - IAP_PAGE_SIZE))) {
        return 0U;
    }
    return (((address - IAP_APP_ADDR) % IAP_PAGE_SIZE) == 0U) ? 1U : 0U;
}

/* Set APP stack and branch without using the bootloader stack again. */
/* 切换到 APP 栈后直接跳转，不再访问 IAP 栈。 */
__attribute__((naked, noreturn)) static void start_app(uint32_t msp, uint32_t reset)
{
    __ASM volatile ("msr msp, r0\n"
                    "cpsie i\n"
                    "bx r1\n");
}

/* Jump to APP after disabling bootloader interrupts / 关闭引导程序中断后跳转 APP. */
static void jump_to_app(void)
{
    const uint32_t app_msp = *(const uint32_t *)IAP_APP_ADDR;
    const uint32_t app_reset = *(const uint32_t *)(IAP_APP_ADDR + 4U);

    if (iap_app_is_valid() == 0U) {
        return;
    }
    __disable_irq();
    USART1->CR1 = 0U;
    USART1->CR3 = 0U;
    SysTick->CTRL = 0U;
    SysTick->LOAD = 0U;
    SysTick->VAL = 0U;
    NVIC->ICER[0] = 0xFFFFFFFFU;
    NVIC->ICPR[0] = 0xFFFFFFFFU;
    SCB->VTOR = IAP_APP_ADDR;
    __DSB();
    __ISB();
    start_app(app_msp, app_reset);
}

static void iap_send_status(iap_status_t status)
{
    const uint8_t value = (uint8_t)status;
    APP_UsartSend(&value, 1U);
}

/* Process one START packet / 处理一个 START 数据包. */
static iap_status_t iap_start_upgrade(const uint8_t *packet)
{
    if ((packet[1] != IAP_TYPE_START) ||
        (packet[2] != IAP_TARGET_SINGLE_APP)) {
        return IAP_RES_PARAM_INVALID;
    }
    if (iap_crc_bytes(&packet[1], 2U) != read_be32(&packet[3])) {
        return IAP_RES_VERIFY_CRC;
    }
    if (flash_erase_page(IAP_APP_ADDR_MAX - IAP_PAGE_SIZE) == 0U) {
        return IAP_RES_FLASH_ERR;
    }
    s_expected_addr = IAP_APP_ADDR;
    s_iap_state = IAP_STATE_RECEIVING;
    return IAP_RES_OK;
}

/* Process one DATA or END packet / 处理一个 DATA 或 END 数据包. */
static iap_status_t iap_write_data_frame(const uint8_t *packet)
{
    const uint8_t type = packet[1];
    const uint32_t address = read_be32(&packet[2]);

    if ((type != IAP_TYPE_DATA) && (type != IAP_TYPE_END)) {
        return IAP_RES_PARAM_INVALID;
    }
    if (iap_crc_bytes(&packet[1], 133U) != read_be32(&packet[134])) {
        return IAP_RES_VERIFY_CRC;
    }
    if ((iap_page_address_is_valid(address) == 0U) ||
        ((type == IAP_TYPE_END) &&
         (address != IAP_APP_LAST_PAGE_ADDR) &&
         (address != IAP_USER_LAST_PAGE_ADDR)) ||
        ((type == IAP_TYPE_DATA) && (address == IAP_USER_LAST_PAGE_ADDR))) {
        return IAP_RES_ADDR_LOGIC;
    }
    if (address == s_expected_addr) {
        if (flash_write_page(address, &packet[6]) == 0U) {
            return IAP_RES_FLASH_ERR;
        }
        s_expected_addr += IAP_PAGE_SIZE;
    } else if ((address + IAP_PAGE_SIZE) != s_expected_addr) {
        return IAP_RES_ADDR_LOGIC;
    } else if (flash_page_is_equal(address, &packet[6]) == 0U) {
        return IAP_RES_ADDR_LOGIC;
    }
    if (type == IAP_TYPE_END) {
        const uint32_t expected_end =
            (address == IAP_APP_LAST_PAGE_ADDR) ? IAP_APP_ADDR_MAX : IAP_WRITE_ADDR_MAX;

        if ((s_expected_addr != expected_end) || (iap_app_is_valid() == 0U)) {
            return IAP_RES_VERIFY_CRC;
        }
    }
    return IAP_RES_OK;
}

/* Dispatch a received packet and return its status / 分发接收数据包并返回状态. */
static void iap_process_packet(const uint8_t *packet, uint16_t length)
{
    iap_status_t status = IAP_RES_CMD_FAIL;
    uint8_t reset_after_ack = 0U;

    s_last_tick = millis();
    if ((length == 1U) && (packet[0] == IAP_ENABLE_COMMAND)) {
        if ((s_iap_state == IAP_STATE_WAIT_ENABLE) ||
            (s_iap_state == IAP_STATE_WAIT_START)) {
            s_iap_state = IAP_STATE_WAIT_START;
            APP_UsartSetFrameMode(1U);
            status = IAP_RES_OK;
        }
    } else if (((length == IAP_START_FRAME_SIZE) ||
                (length == IAP_DATA_FRAME_SIZE)) &&
               (packet[0] == IAP_FRAME_HEADER) &&
               (packet[length - 1U] == IAP_FRAME_TAIL)) {
        if ((length == IAP_START_FRAME_SIZE) &&
            ((s_iap_state == IAP_STATE_WAIT_START) ||
             (s_iap_state == IAP_STATE_RECEIVING))) {
            status = iap_start_upgrade(packet);
        } else if ((length == IAP_DATA_FRAME_SIZE) &&
                   (s_iap_state == IAP_STATE_RECEIVING)) {
            status = iap_write_data_frame(packet);
            if ((status == IAP_RES_OK) && (packet[1] == IAP_TYPE_END)) {
                reset_after_ack = 1U;
            }
        }
    } else {
        status = (packet[0] == IAP_FRAME_HEADER) ? IAP_RES_PKT_TAIL : IAP_RES_PKT_HEADER;
    }

    iap_send_status(status);
    if (reset_after_ack != 0U) {
        NVIC_SystemReset();
    }
}

void APP_IapInit(void)
{
    s_iap_state = IAP_STATE_WAIT_ENABLE;
    s_expected_addr = IAP_APP_ADDR;
    s_last_tick = millis();
    APP_UsartSetFrameMode(0U);
}

void APP_IapTask(void)
{
    uint8_t packet[IAP_RX_PACKET_MAX_SIZE];
    uint16_t length = 0U;
    const uint32_t timeout = (s_iap_state == IAP_STATE_RECEIVING) ?
                             IAP_TRANSFER_TIMEOUT_MS : IAP_WAIT_ENABLE_MS;

    if (APP_UsartTakePacket(packet, sizeof(packet), &length) != 0U) {
        iap_process_packet(packet, length);
    }
    if ((uint32_t)(millis() - s_last_tick) >= timeout) {
        jump_to_app();
        s_iap_state = IAP_STATE_WAIT_ENABLE;
        s_last_tick = millis();
        APP_UsartSetFrameMode(0U);
    }
}
