#include "seeedbuzzer.h"

/* ======================================
   Initialize GPIO
   ====================================== */
void SeeedBuzzer_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    BUZZER_GPIO_CLK_ENABLE();

    GPIO_InitStruct.Pin = BUZZER_GPIO_PIN;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;

    HAL_GPIO_Init(BUZZER_GPIO_PORT, &GPIO_InitStruct);

    HAL_GPIO_WritePin(BUZZER_GPIO_PORT, BUZZER_GPIO_PIN, GPIO_PIN_RESET);
}

/* ======================================
   Turn ON
   ====================================== */
void SeeedBuzzer_On(void)
{
    HAL_GPIO_WritePin(BUZZER_GPIO_PORT, BUZZER_GPIO_PIN, GPIO_PIN_SET);
}

/* ======================================
   Turn OFF
   ====================================== */
void SeeedBuzzer_Off(void)
{
    HAL_GPIO_WritePin(BUZZER_GPIO_PORT, BUZZER_GPIO_PIN, GPIO_PIN_RESET);
}

/* ======================================
   Toggle
   ====================================== */
void SeeedBuzzer_Toggle(void)
{
    HAL_GPIO_TogglePin(BUZZER_GPIO_PORT, BUZZER_GPIO_PIN);
}

/* ======================================
   Blocking Beep
   ====================================== */
void SeeedBuzzer_Beep(uint16_t duration_ms)
{
    SeeedBuzzer_On();
    HAL_Delay(duration_ms);
    SeeedBuzzer_Off();
}

void SeeedBuzzer_Alert(uint16_t duration_ms, uint16_t wait_ms)
{
    SeeedBuzzer_On();
    HAL_Delay(duration_ms);
    SeeedBuzzer_Off();
    HAL_Delay(wait_ms);
    SeeedBuzzer_On();
    HAL_Delay(duration_ms);
    SeeedBuzzer_Off();
}
