#include "../common/bsp.h"

// 作业 1-2：
// 2 个或 4 个 LED 持续流动显示（流水/跑马灯）
#ifndef LED_FLOW_COUNT
#define LED_FLOW_COUNT 4
#endif

int main(void) {
  BSP_Init();
  BSP_LED_AllOff();

  uint32_t idx = 0;
  while (1) {
    BSP_LED_AllOff();
    BSP_LED_Set((BSP_Led)(idx % LED_FLOW_COUNT), true);

    idx = (idx + 1) % LED_FLOW_COUNT;
    HAL_Delay(200);
  }
}

