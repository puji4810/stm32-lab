#include "../common/bsp.h"
#include "../common/uart.h"

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

// 作业 2-1：
// 在 USART1 的接收中断中实现：统计收到的数据长度，并通过 USART1 回传。
//
// 这里使用“逐字节 RX 中断 + 以回车/换行作为一帧结束”的方式统计长度。

static volatile uint8_t g_rx_byte = 0;
static volatile uint16_t g_rx_len = 0;
static volatile bool g_frame_ready = false;
static uint8_t g_buf[128];

static void start_rx_it(void) {
  (void)HAL_UART_Receive_IT(&huart1, (uint8_t *)&g_rx_byte, 1);
}

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart) {
  if (huart->Instance != USART1) {
    return;
  }

  const uint8_t b = g_rx_byte;

  if (b == '\r' || b == '\n') {
    g_frame_ready = true;
  } else if (!g_frame_ready) {
    if (g_rx_len < (uint16_t)sizeof(g_buf)) {
      g_buf[g_rx_len++] = b;
    } else {
      g_frame_ready = true;
    }
  }

  start_rx_it();
}

int main(void) {
  BSP_Init();
  BSP_LED_AllOff();

  BSP_UART1_Init(115200);
  BSP_UART_SendString(&huart1, "\r\n[HW2-1] USART1 RX interrupt length echo\r\n",
                      1000);
  BSP_UART_SendString(&huart1,
                      "Type something and end with Enter (CR/LF).\r\n", 1000);

  start_rx_it();

  char line[64];
  while (1) {
    if (!g_frame_ready) {
      continue;
    }

    const uint16_t len = g_rx_len;
    g_rx_len = 0;
    g_frame_ready = false;

    (void)snprintf(line, sizeof(line), "LEN=%u\r\n", (unsigned)len);
    (void)BSP_UART_SendString(&huart1, line, 1000);
    if (len > 0) {
      (void)BSP_UART_Send(&huart1, g_buf, len, 1000);
    }
    (void)BSP_UART_SendString(&huart1, "\r\n", 1000);
  }
}

