#pragma once

#include "stm32f1xx_hal.h"
#include <stddef.h>
#include <stdint.h>

extern UART_HandleTypeDef huart1;
extern UART_HandleTypeDef huart2;

void BSP_UART1_Init(uint32_t baudrate);
void BSP_UART2_Init(uint32_t baudrate);

HAL_StatusTypeDef BSP_UART_Send(UART_HandleTypeDef *huart, const uint8_t *data,
                                size_t len, uint32_t timeout_ms);
HAL_StatusTypeDef BSP_UART_SendString(UART_HandleTypeDef *huart,
                                      const char *str,
                                      uint32_t timeout_ms);

