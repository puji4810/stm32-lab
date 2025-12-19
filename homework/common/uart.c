#include "uart.h"

UART_HandleTypeDef huart1 = {0};
UART_HandleTypeDef huart2 = {0};

static void gpio_uart1_init(void);
static void gpio_uart2_init(void);

void BSP_UART1_Init(uint32_t baudrate) {
  __HAL_RCC_AFIO_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_USART1_CLK_ENABLE();

  gpio_uart1_init();

  huart1.Instance = USART1;
  huart1.Init.BaudRate = (uint32_t)baudrate;
  huart1.Init.WordLength = UART_WORDLENGTH_8B;
  huart1.Init.StopBits = UART_STOPBITS_1;
  huart1.Init.Parity = UART_PARITY_NONE;
  huart1.Init.Mode = UART_MODE_TX_RX;
  huart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart1.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart1) != HAL_OK) {
    while (1) {
    }
  }

  HAL_NVIC_SetPriority(USART1_IRQn, 1, 0);
  HAL_NVIC_EnableIRQ(USART1_IRQn);
}

void BSP_UART2_Init(uint32_t baudrate) {
  __HAL_RCC_AFIO_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_USART2_CLK_ENABLE();

  gpio_uart2_init();

  huart2.Instance = USART2;
  huart2.Init.BaudRate = (uint32_t)baudrate;
  huart2.Init.WordLength = UART_WORDLENGTH_8B;
  huart2.Init.StopBits = UART_STOPBITS_1;
  huart2.Init.Parity = UART_PARITY_NONE;
  huart2.Init.Mode = UART_MODE_TX_RX;
  huart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart2.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart2) != HAL_OK) {
    while (1) {
    }
  }

  HAL_NVIC_SetPriority(USART2_IRQn, 1, 0);
  HAL_NVIC_EnableIRQ(USART2_IRQn);
}

HAL_StatusTypeDef BSP_UART_Send(UART_HandleTypeDef *huart, const uint8_t *data,
                                size_t len, uint32_t timeout_ms) {
  return HAL_UART_Transmit(huart, (uint8_t *)data, (uint16_t)len, timeout_ms);
}

HAL_StatusTypeDef BSP_UART_SendString(UART_HandleTypeDef *huart,
                                      const char *str,
                                      uint32_t timeout_ms) {
  size_t len = 0;
  while (str[len] != '\0') {
    len++;
  }
  return BSP_UART_Send(huart, (const uint8_t *)str, len, timeout_ms);
}

static void gpio_uart1_init(void) {
  GPIO_InitTypeDef gpio = {0};

  // USART1 TX: PA9
  gpio.Pin = GPIO_PIN_9;
  gpio.Mode = GPIO_MODE_AF_PP;
  gpio.Speed = GPIO_SPEED_FREQ_HIGH;
  HAL_GPIO_Init(GPIOA, &gpio);

  // USART1 RX: PA10
  gpio.Pin = GPIO_PIN_10;
  gpio.Mode = GPIO_MODE_INPUT;
  gpio.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(GPIOA, &gpio);
}

static void gpio_uart2_init(void) {
  GPIO_InitTypeDef gpio = {0};

  // USART2 TX: PA2
  gpio.Pin = GPIO_PIN_2;
  gpio.Mode = GPIO_MODE_AF_PP;
  gpio.Speed = GPIO_SPEED_FREQ_HIGH;
  HAL_GPIO_Init(GPIOA, &gpio);

  // USART2 RX: PA3
  gpio.Pin = GPIO_PIN_3;
  gpio.Mode = GPIO_MODE_INPUT;
  gpio.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(GPIOA, &gpio);
}

