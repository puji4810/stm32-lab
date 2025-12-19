#include "../common/bsp.h"

#include <stdint.h>

// 作业 2-2：
// 在外部中断中实现：通过 4 个按键控制 4 个 LED。
//
// 由于你实际只有 1 个物理按键，这里用 EXTI0(PA0) 的一次触发依次模拟 KEY1~KEY4 循环。

static volatile uint32_t g_last_tick = 0;
static volatile uint8_t g_next_key = 1; // 1..4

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

void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin) {
  if (GPIO_Pin != BSP_PHYS_KEY_PIN) {
    return;
  }

  const uint32_t now = HAL_GetTick();
  if ((now - g_last_tick) < 50U) { // 简单消抖
    return;
  }
  g_last_tick = now;

  const uint8_t key = g_next_key;
  g_next_key++;
  if (g_next_key > 4) {
    g_next_key = 1;
  }

  BSP_LED_Toggle((BSP_Led)(key - 1U));
}

int main(void) {
  BSP_Init();
  BSP_LED_AllOff();

  key_exti_init();

  while (1) {
    // 逻辑都在 EXTI 回调中完成
    __WFI();
  }
}

