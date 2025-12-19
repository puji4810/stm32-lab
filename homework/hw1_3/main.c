#include "../common/bsp.h"

// 作业 1-3：
// 用 4 个 KEY 控制 4 个 LED 的状态（每个键翻转对应的灯）
//
// 只有 1 个物理按键时：每按一次会依次模拟 KEY1~KEY4 循环触发。
int main(void) {
  BSP_Init();
  BSP_LED_AllOff();

  bool led_state[BSP_LED_COUNT] = {0};

  while (1) {
    const uint8_t key = BSP_VKey_WaitPress(); // 1..4
    const uint32_t i = (uint32_t)(key - 1U);

    led_state[i] = !led_state[i];
    BSP_LED_Set((BSP_Led)i, led_state[i]);
  }
}

