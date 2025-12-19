#include "stm32f1xx_hal.h"
#include "timer.h"
#include "uart.h"

void SysTick_Handler(void) {
  HAL_IncTick();
  HAL_SYSTICK_IRQHandler();
}

void USART1_IRQHandler(void) { HAL_UART_IRQHandler(&huart1); }

void USART2_IRQHandler(void) { HAL_UART_IRQHandler(&huart2); }

void EXTI0_IRQHandler(void) { HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_0); }

void EXTI15_10_IRQHandler(void) { HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_13); }

void TIM6_IRQHandler(void) { HAL_TIM_IRQHandler(&htim6); }
