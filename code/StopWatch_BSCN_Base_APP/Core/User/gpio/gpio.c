#include "gpio.h"

#include "py32l020_ll_bus.h"
#include "py32l020_ll_gpio.h"
#include "sys_timer.h"

volatile uint8_t sd_card_inserted = 0U;
volatile uint8_t lora_reset_flag = LORA_RESET_IDLE;

static void APP_GpioOutputConfig(GPIO_TypeDef *GPIOx, uint32_t pin, uint32_t output_type, uint32_t pull, uint8_t default_level)
{
    /* Set output level before enabling output mode to avoid glitches */
    LL_GPIO_InitTypeDef GPIO_InitStruct = {0};

    if (default_level) {
        LL_GPIO_SetOutputPin(GPIOx, pin);
    } else {
        LL_GPIO_ResetOutputPin(GPIOx, pin);
    }

    GPIO_InitStruct.Pin        = pin;
    GPIO_InitStruct.Mode       = LL_GPIO_MODE_OUTPUT;
    GPIO_InitStruct.Speed      = LL_GPIO_SPEED_FREQ_HIGH;
    GPIO_InitStruct.OutputType = output_type;
    GPIO_InitStruct.Pull       = pull;
    LL_GPIO_Init(GPIOx, &GPIO_InitStruct);
}

static void APP_GpioInputConfig(GPIO_TypeDef *GPIOx, uint32_t pin, uint32_t pull)
{
    /* Set GPIO pin to input mode */
    LL_GPIO_InitTypeDef GPIO_InitStruct = {0};

    GPIO_InitStruct.Pin  = pin;
    GPIO_InitStruct.Mode = LL_GPIO_MODE_INPUT;
    GPIO_InitStruct.Pull = pull;
    LL_GPIO_Init(GPIOx, &GPIO_InitStruct);
}

void APP_GPIOConfig(void)
{
    GPIOB_CLK_ENABLE();

    /* SEN_PWR_EN: active-low push-pull output, no pull, default high (off) */
    APP_GpioOutputConfig(SEN_PWR_EN_GPIO_PORT, SEN_PWR_EN_GPIO_PIN,
                         LL_GPIO_OUTPUT_PUSHPULL, LL_GPIO_PULL_NO, 1);

    /* LORA_SW: push-pull output, no pull, default low */
    APP_GpioOutputConfig(LORA_SW_GPIO_PORT, LORA_SW_GPIO_PIN,
                         LL_GPIO_OUTPUT_PUSHPULL, LL_GPIO_PULL_NO, 0);

    /* LORA_PWR_EN: active-low push-pull output, no pull, default high (off) */
    APP_GpioOutputConfig(LORA_PWR_EN_GPIO_PORT, LORA_PWR_EN_GPIO_PIN,
                         LL_GPIO_OUTPUT_PUSHPULL, LL_GPIO_PULL_NO, 1);

    /* LORA_RST: push-pull output, no pull, default high */
    APP_GpioOutputConfig(LORA_RST_GPIO_PORT, LORA_RST_GPIO_PIN,
                         LL_GPIO_OUTPUT_PUSHPULL, LL_GPIO_PULL_NO, 1);

    /* TF_PWR_EN: active-low push-pull output, no pull, default high (off) */
    APP_GpioOutputConfig(TF_PWR_EN_GPIO_PORT, TF_PWR_EN_GPIO_PIN,
                         LL_GPIO_OUTPUT_PUSHPULL, LL_GPIO_PULL_NO, 1);

    /* SD_DET: input with pull-up */
    APP_GpioInputConfig(SD_DET_GPIO_PORT, SD_DET_GPIO_PIN, LL_GPIO_PULL_UP);
}

void APP_SdCardDetect(void)
{
    sd_card_inserted = (LL_GPIO_IsInputPinSet(SD_DET_GPIO_PORT,
                                              SD_DET_GPIO_PIN) == 0U) ? 1U : 0U;
}

void APP_SenPowerSet(uint8_t enable)
{
    if (enable != 0U) {
        LL_GPIO_ResetOutputPin(SEN_PWR_EN_GPIO_PORT, SEN_PWR_EN_GPIO_PIN);
    } else {
        LL_GPIO_SetOutputPin(SEN_PWR_EN_GPIO_PORT, SEN_PWR_EN_GPIO_PIN);
    }
}

void APP_LoraSwitchSet(uint8_t enable)
{
    if (enable != 0U) {
        LL_GPIO_SetOutputPin(LORA_SW_GPIO_PORT, LORA_SW_GPIO_PIN);
    } else {
        LL_GPIO_ResetOutputPin(LORA_SW_GPIO_PORT, LORA_SW_GPIO_PIN);
    }
}

void APP_LoraPowerSet(uint8_t enable)
{
    if (enable != 0U) {
        LL_GPIO_ResetOutputPin(LORA_PWR_EN_GPIO_PORT, LORA_PWR_EN_GPIO_PIN);
    } else {
        LL_GPIO_SetOutputPin(LORA_PWR_EN_GPIO_PORT, LORA_PWR_EN_GPIO_PIN);
    }
}

void APP_TfPowerSet(uint8_t enable)
{
    if (enable != 0U) {
        LL_GPIO_ResetOutputPin(TF_PWR_EN_GPIO_PORT, TF_PWR_EN_GPIO_PIN);
    } else {
        LL_GPIO_SetOutputPin(TF_PWR_EN_GPIO_PORT, TF_PWR_EN_GPIO_PIN);
    }
}

void APP_ControlOutputsSet(uint8_t mask)
{
    const uint32_t enable_pins = SEN_PWR_EN_GPIO_PIN | LORA_SW_GPIO_PIN |
                                 LORA_PWR_EN_GPIO_PIN | TF_PWR_EN_GPIO_PIN;
    const uint32_t active_low_pins = SEN_PWR_EN_GPIO_PIN |
                                     LORA_PWR_EN_GPIO_PIN |
                                     TF_PWR_EN_GPIO_PIN;
    const uint32_t logical_enable_pins =
        (((uint32_t)mask & 0x07U) << 3U) |
        (((uint32_t)mask & 0x08U) >> 3U);
    const uint32_t set_pins =
        (active_low_pins & ~logical_enable_pins) |
        (LORA_SW_GPIO_PIN & logical_enable_pins);

    LL_GPIO_ResetOutputPin(GPIOB, enable_pins & ~set_pins);
    LL_GPIO_SetOutputPin(GPIOB, set_pins);
}

uint8_t APP_ControlOutputsGet(void)
{
    uint8_t mask = 0U;

    /* Convert physical GPIO levels back to logical enable states. */
    if (LL_GPIO_IsOutputPinSet(SEN_PWR_EN_GPIO_PORT,
                               SEN_PWR_EN_GPIO_PIN) == 0U) {
        mask |= 0x01U;
    }
    if (LL_GPIO_IsOutputPinSet(LORA_SW_GPIO_PORT,
                               LORA_SW_GPIO_PIN) != 0U) {
        mask |= 0x02U;
    }
    if (LL_GPIO_IsOutputPinSet(LORA_PWR_EN_GPIO_PORT,
                               LORA_PWR_EN_GPIO_PIN) == 0U) {
        mask |= 0x04U;
    }
    if (LL_GPIO_IsOutputPinSet(TF_PWR_EN_GPIO_PORT,
                               TF_PWR_EN_GPIO_PIN) == 0U) {
        mask |= 0x08U;
    }

    return mask;
}

void APP_LoraReset(void)
{
    static uint32_t reset_start_tick = 0U;

    if (lora_reset_flag == LORA_RESET_REQUEST) {
        /* Pull the LoRa reset pin low and start the 100 ms timer. */
        LL_GPIO_ResetOutputPin(LORA_RST_GPIO_PORT, LORA_RST_GPIO_PIN);
        reset_start_tick = Get_SysTick_Counter();
        lora_reset_flag = LORA_RESET_ACTIVE;
    } else if ((lora_reset_flag == LORA_RESET_ACTIVE) &&
               ((uint32_t)(Get_SysTick_Counter() - reset_start_tick) >= 100U)) {
        /* Release the LoRa reset pin after 100 ms. */
        LL_GPIO_SetOutputPin(LORA_RST_GPIO_PORT, LORA_RST_GPIO_PIN);
        lora_reset_flag = LORA_RESET_IDLE;
    } else if (lora_reset_flag > LORA_RESET_ACTIVE) {
        /* Recover safely from an invalid reset state. */
        LL_GPIO_SetOutputPin(LORA_RST_GPIO_PORT, LORA_RST_GPIO_PIN);
        lora_reset_flag = LORA_RESET_IDLE;
    }
}
