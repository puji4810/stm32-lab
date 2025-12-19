#pragma once

#include "stm32f1xx_hal.h"
#include <stdbool.h>
#include <stdint.h>

// -----------------------------------------------------------------------------
// Board configuration
// -----------------------------------------------------------------------------
// 你的板子只有 1 个 KEY：按下后会“虚拟成”KEY1~KEY4 循环触发。
#ifndef BSP_USE_VIRTUAL_KEYS
#define BSP_USE_VIRTUAL_KEYS 1
#endif

// 物理按键（默认使用 PA0 / WKUP，按下为高电平）
#ifndef BSP_PHYS_KEY_GPIO
#define BSP_PHYS_KEY_GPIO GPIOA
#endif
#ifndef BSP_PHYS_KEY_PIN
#define BSP_PHYS_KEY_PIN GPIO_PIN_0
#endif
#ifndef BSP_PHYS_KEY_ACTIVE_LOW
#define BSP_PHYS_KEY_ACTIVE_LOW 0
#endif

// 物理 LED（默认使用 RGB 三色灯：PB0/PB1/PB5，低电平点亮）
// 如果你只有 1 个 LED，也没关系：只看 LED1 的变化即可。
#ifndef BSP_LED_ACTIVE_LOW
#define BSP_LED_ACTIVE_LOW 1
#endif

typedef enum {
  BSP_LED1 = 0,
  BSP_LED2 = 1,
  BSP_LED3 = 2,
  BSP_LED4 = 3,
  BSP_LED_COUNT = 4,
} BSP_Led;

// 初始化 HAL + 时钟 + GPIO
void BSP_Init(void);

// LED 控制
void BSP_LED_AllOff(void);
void BSP_LED_Set(BSP_Led led, bool on);
void BSP_LED_Toggle(BSP_Led led);

// 阻塞等待一次“按下并松开”，返回 true 表示检测到有效按键
bool BSP_Key_WaitPressRelease(uint32_t debounce_ms);

// 阻塞等待“虚拟按键”（1~4），如果 BSP_USE_VIRTUAL_KEYS=1 则每按一次物理键循环返回
uint8_t BSP_VKey_WaitPress(void);

