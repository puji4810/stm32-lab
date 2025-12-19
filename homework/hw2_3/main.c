#include "../common/bsp.h"
#include "../common/uart.h"

#include <stdbool.h>
#include <stdint.h>

// 作业 2-3：
// 两个主板通过串口连接：主板1按键1控制主板2的LED1亮灭（以此类推，涉及通讯协议）。
//
// 说明：
// - 这里用 USART2 (PA2/PA3) 作为两板互联串口（方便与 PC 的 USART1 区分）。
// - 协议：发送单字节 '1'..'4' 表示“翻转对方对应 LED1..LED4”。
// - 只有 1 个物理按键：每触发一次 EXTI，依次虚拟 KEY1~KEY4 循环发送。
//
// 两块板子烧同一个程序即可：双方都能发送/接收并控制对方 LED。

static volatile uint8_t g_rx_byte = 0;
static volatile uint32_t g_last_tick = 0;
static volatile uint8_t g_next_key = 1; // 1..4

static void start_link_rx_it(void) {
  (void)HAL_UART_Receive_IT(&huart2, (uint8_t *)&g_rx_byte, 1);
}

static void link_send_key(uint8_t key_1_to_4) {
  const uint8_t b = (uint8_t)('0' + key_1_to_4);
  (void)HAL_UART_Transmit(&huart2, (uint8_t *)&b, 1, 1000);
}

static void key_exti_init(void) {
  GPIO_InitTypeDef gpio = {0};

  __HAL_RCC_AFIO_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();

  gpio.Pin = BSP_PHYS_KEY_PIN;
  gpio.Mode = BSP_PHYS_KEY_ACTIVE_LOW ? GPIO_MODE_IT_FALLING : GPIO_MODE_IT_RISING;
  gpio.Pull = BSP_PHYS_KEY_ACTIVE_LOW ? GPIO_PULLUP : GPIO_PULLDOWN;
  HAL_GPIO_Init(BSP_PHYS_KEY_GPIO, &gpio);

  HAL_NVIC_SetPriority(EXTI0_IRQn, 2, 0);
  HAL_NVIC_EnableIRQ(EXTI0_IRQn);
}

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart) {
  if (huart->Instance != USART2) {
    return;
  }

  const uint8_t b = g_rx_byte;
  if (b >= '1' && b <= '4') {
    const uint8_t idx = (uint8_t)(b - '1');
    BSP_LED_Toggle((BSP_Led)idx);
  }

  start_link_rx_it();
}

void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin) {
  if (GPIO_Pin != BSP_PHYS_KEY_PIN) {
    return;
  }

  const uint32_t now = HAL_GetTick();
  if ((now - g_last_tick) < 50U) {
    return;
  }
  g_last_tick = now;

  const uint8_t key = g_next_key;
  g_next_key++;
  if (g_next_key > 4) {
    g_next_key = 1;
  }

  link_send_key(key);
}

int main(void) {
  BSP_Init();
  BSP_LED_AllOff();

  BSP_UART2_Init(115200);
  start_link_rx_it();

  key_exti_init();

  while (1) {
    __WFI();
  }
}

