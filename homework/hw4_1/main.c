#include "../common/bsp.h"
#include "../common/timer.h"

#include <stdint.h>

// 作业4-1：
// 使用基本定时器 TIM6 的中断方式实现 LED 流水灯效果，
// 并且每个 LED 的状态反转间隔时间为 1s。
//
// 只有 1 个物理 LED 时：你会看到每秒闪烁（因为 LED4 复用 LED1）。

static volatile uint8_t g_idx = 0; // 0..3

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim) {
  if (htim->Instance != TIM6) {
    return;
  }

  BSP_LED_Toggle((BSP_Led)g_idx);
  g_idx = (uint8_t)((g_idx + 1U) % 4U);
}

int main(void) {
  BSP_Init();
  BSP_LED_AllOff();

  BSP_TIM6_Init_1Hz();

  while (1) {
    __WFI();
  }
}

