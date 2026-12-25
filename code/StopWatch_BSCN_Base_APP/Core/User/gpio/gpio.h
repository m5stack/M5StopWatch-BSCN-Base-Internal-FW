#ifndef __GPIO_H__
#define __GPIO_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"

#define GPIOB_CLK_ENABLE() LL_IOP_GRP1_EnableClock(LL_IOP_GRP1_PERIPH_GPIOB)

#define SD_DET_GPIO_PORT GPIOB
#define SD_DET_GPIO_PIN  LL_GPIO_PIN_2

#define SEN_PWR_EN_GPIO_PORT GPIOB
#define SEN_PWR_EN_GPIO_PIN  LL_GPIO_PIN_3

#define LORA_SW_GPIO_PORT GPIOB
#define LORA_SW_GPIO_PIN  LL_GPIO_PIN_4

#define LORA_PWR_EN_GPIO_PORT GPIOB
#define LORA_PWR_EN_GPIO_PIN  LL_GPIO_PIN_5

#define LORA_RST_GPIO_PORT GPIOB
#define LORA_RST_GPIO_PIN  LL_GPIO_PIN_1

#define TF_PWR_EN_GPIO_PORT GPIOB
#define TF_PWR_EN_GPIO_PIN  LL_GPIO_PIN_0

#define LORA_RESET_IDLE     0U
#define LORA_RESET_REQUEST  1U
#define LORA_RESET_ACTIVE   2U

extern volatile uint8_t sd_card_inserted;
extern volatile uint8_t lora_reset_flag;

void APP_GPIOConfig(void);
void APP_SdCardDetect(void);
void APP_SenPowerSet(uint8_t enable);
void APP_LoraSwitchSet(uint8_t enable);
void APP_LoraPowerSet(uint8_t enable);
void APP_TfPowerSet(uint8_t enable);
void APP_ControlOutputsSet(uint8_t mask);
uint8_t APP_ControlOutputsGet(void);
void APP_LoraReset(void);

#ifdef __cplusplus
}
#endif

#endif /* __GPIO_H__ */
