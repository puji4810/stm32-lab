#include "../common/bsp.h"

// 作业 1-1：
// 每当检测到按下 KEY_UP，控制 LED1 状态翻转（亮<->灭）
int main(void) {
  BSP_Init();
  BSP_LED_AllOff();

  while (1) {
    if (BSP_Key_WaitPressRelease(20)) {
      BSP_LED_Toggle(BSP_LED1);
    }
  }
}

