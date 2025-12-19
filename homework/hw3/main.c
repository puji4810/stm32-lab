#include "../common/bsp.h"
#include "../common/uart.h"

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

// 作业3：
// 通过电脑端发送字符控制开发板上 4 盏 LED 亮灭。
//
// USART1（PA9/PA10）连接电脑串口。
// 命令（单字符）：
//   '1'..'4' : 翻转 LED1..LED4
//   'a'      : 全亮
//   'o'      : 全灭
//   's'      : 打印帮助

static volatile uint8_t g_rx = 0;
static bool g_led_state[BSP_LED_COUNT] = {0};

static void start_rx_it(void) {
  (void)HAL_UART_Receive_IT(&huart1, (uint8_t *)&g_rx, 1);
}

static void print_help(void) {
  BSP_UART_SendString(&huart1, "\r\n[HW3] LED control commands:\r\n", 1000);
  BSP_UART_SendString(&huart1, "  1..4 : toggle LED1..LED4\r\n", 1000);
  BSP_UART_SendString(&huart1, "  a    : all on\r\n", 1000);
  BSP_UART_SendString(&huart1, "  o    : all off\r\n", 1000);
  BSP_UART_SendString(&huart1, "  s    : show this help\r\n", 1000);
}

static void set_all(bool on) {
  for (uint32_t i = 0; i < BSP_LED_COUNT; i++) {
    g_led_state[i] = on;
    BSP_LED_Set((BSP_Led)i, on);
  }
}

static void toggle_one(uint8_t led_1_to_4) {
  const uint32_t idx = (uint32_t)(led_1_to_4 - 1U);
  g_led_state[idx] = !g_led_state[idx];
  BSP_LED_Set((BSP_Led)idx, g_led_state[idx]);
}

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart) {
  if (huart->Instance != USART1) {
    return;
  }

  const uint8_t c = g_rx;

  if (c >= '1' && c <= '4') {
    toggle_one((uint8_t)(c - '0'));
  } else if (c == 'a' || c == 'A') {
    set_all(true);
  } else if (c == 'o' || c == 'O') {
    set_all(false);
  } else if (c == 's' || c == 'S' || c == '?' || c == 'h' || c == 'H') {
    print_help();
  }

  start_rx_it();
}

int main(void) {
  BSP_Init();
  BSP_LED_AllOff();
  for (uint32_t i = 0; i < BSP_LED_COUNT; i++) {
    g_led_state[i] = false;
  }

  BSP_UART1_Init(115200);
  print_help();

  start_rx_it();

  char line[64];
  while (1) {
    (void)snprintf(line, sizeof(line),
                   "\r\nState: L1=%u L2=%u L3=%u L4=%u\r\n",
                   (unsigned)g_led_state[0], (unsigned)g_led_state[1],
                   (unsigned)g_led_state[2], (unsigned)g_led_state[3]);
    BSP_UART_SendString(&huart1, line, 1000);
    HAL_Delay(1000);
  }
}

