#include "timer.h"

TIM_HandleTypeDef htim6 = {0};

void BSP_TIM6_Init_1Hz(void) {
  __HAL_RCC_TIM6_CLK_ENABLE();

  // Assume TIM6 clock = 72MHz (APB1=36MHz with x2 timer clock on STM32F1 @72MHz)
  // 72MHz / 7200 = 10kHz; 10kHz / 10000 = 1Hz
  htim6.Instance = TIM6;
  htim6.Init.Prescaler = 7200 - 1;
  htim6.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim6.Init.Period = 10000 - 1;
  htim6.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;

  if (HAL_TIM_Base_Init(&htim6) != HAL_OK) {
    while (1) {
    }
  }

  HAL_NVIC_SetPriority(TIM6_IRQn, 2, 0);
  HAL_NVIC_EnableIRQ(TIM6_IRQn);

  if (HAL_TIM_Base_Start_IT(&htim6) != HAL_OK) {
    while (1) {
    }
  }
}

