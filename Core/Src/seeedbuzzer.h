#ifndef __SEEEDBUZZER_H
#define __SEEEDBUZZER_H

#include "stm32l4xx_hal.h"

/* ======================================
   Grove Buzzer (D6 → PA8)
   ====================================== */

#define BUZZER_GPIO_PORT    GPIOB
#define BUZZER_GPIO_PIN     GPIO_PIN_1
#define BUZZER_GPIO_CLK_ENABLE()   __HAL_RCC_GPIOA_CLK_ENABLE()

/* Public Functions */
void SeeedBuzzer_Init(void);
void SeeedBuzzer_On(void);
void SeeedBuzzer_Off(void);
void SeeedBuzzer_Toggle(void);
void SeeedBuzzer_Beep(uint16_t duration_ms);
void SeeedBuzzer_Alert(uint16_t duration_ms, uint16_t wait_ms);

#endif
