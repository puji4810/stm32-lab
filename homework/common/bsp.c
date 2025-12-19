#include "bsp.h"

typedef struct {
  GPIO_TypeDef *port;
  uint16_t pin;
  bool active_low;
} BspLedDesc;

static void SystemClock_Config(void);
static void Error_Handler(void);
static bool phys_key_is_pressed(void);

static const BspLedDesc k_leds[BSP_LED_COUNT] = {
    // LED1..LED3: RGB LED (PB0/PB1/PB5) on 野火F103指南者（低电平点亮）
    {GPIOB, GPIO_PIN_0, BSP_LED_ACTIVE_LOW},
    {GPIOB, GPIO_PIN_1, BSP_LED_ACTIVE_LOW},
    {GPIOB, GPIO_PIN_5, BSP_LED_ACTIVE_LOW},
    // LED4: 没有第 4 颗灯时，先复用 LED1
    {GPIOB, GPIO_PIN_0, BSP_LED_ACTIVE_LOW},
};

void BSP_Init(void) {
  HAL_Init();
  SystemClock_Config();

  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();
  __HAL_RCC_GPIOC_CLK_ENABLE();

  // LEDs
  GPIO_InitTypeDef gpio = {0};
  gpio.Mode = GPIO_MODE_OUTPUT_PP;
  gpio.Speed = GPIO_SPEED_FREQ_LOW;

  gpio.Pin = GPIO_PIN_0 | GPIO_PIN_1 | GPIO_PIN_5;
  HAL_GPIO_Init(GPIOB, &gpio);
  BSP_LED_AllOff();

  // Physical key
  gpio.Pin = BSP_PHYS_KEY_PIN;
  gpio.Mode = GPIO_MODE_INPUT;
  gpio.Pull = BSP_PHYS_KEY_ACTIVE_LOW ? GPIO_PULLUP : GPIO_PULLDOWN;
  HAL_GPIO_Init(BSP_PHYS_KEY_GPIO, &gpio);
}

void BSP_LED_AllOff(void) {
  for (uint32_t i = 0; i < BSP_LED_COUNT; i++) {
    BSP_LED_Set((BSP_Led)i, false);
  }
}

void BSP_LED_Set(BSP_Led led, bool on) {
  if ((uint32_t)led >= BSP_LED_COUNT) {
    return;
  }

  const BspLedDesc d = k_leds[led];
  const bool drive_low = d.active_low ? on : !on;
  HAL_GPIO_WritePin(d.port, d.pin, drive_low ? GPIO_PIN_RESET : GPIO_PIN_SET);
}

void BSP_LED_Toggle(BSP_Led led) {
  if ((uint32_t)led >= BSP_LED_COUNT) {
    return;
  }

  const BspLedDesc d = k_leds[led];
  HAL_GPIO_TogglePin(d.port, d.pin);
}

bool BSP_Key_WaitPressRelease(uint32_t debounce_ms) {
  // wait press
  while (!phys_key_is_pressed()) {
    HAL_Delay(1);
  }

  HAL_Delay(debounce_ms);
  if (!phys_key_is_pressed()) {
    return false;
  }

  // wait release
  while (phys_key_is_pressed()) {
    HAL_Delay(1);
  }
  HAL_Delay(debounce_ms);
  return true;
}

uint8_t BSP_VKey_WaitPress(void) {
  static uint8_t next = 1; // 1..4

  while (!BSP_Key_WaitPressRelease(20)) {
  }

#if BSP_USE_VIRTUAL_KEYS
  const uint8_t out = next;
  next++;
  if (next > 4) {
    next = 1;
  }
  return out;
#else
  // 只有 1 个物理按键时，默认也当作 KEY1
  return 1;
#endif
}

static bool phys_key_is_pressed(void) {
  const GPIO_PinState s = HAL_GPIO_ReadPin(BSP_PHYS_KEY_GPIO, BSP_PHYS_KEY_PIN);
  return BSP_PHYS_KEY_ACTIVE_LOW ? (s == GPIO_PIN_RESET) : (s == GPIO_PIN_SET);
}

static void SystemClock_Config(void) {
  // 72MHz: HSE 8MHz * 9, APB1=36MHz, APB2=72MHz
  RCC_OscInitTypeDef osc = {0};
  RCC_ClkInitTypeDef clk = {0};

  osc.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  osc.HSEState = RCC_HSE_ON;
  osc.HSEPredivValue = RCC_HSE_PREDIV_DIV1;
  osc.HSIState = RCC_HSI_ON;
  osc.PLL.PLLState = RCC_PLL_ON;
  osc.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  osc.PLL.PLLMUL = RCC_PLL_MUL9;
  if (HAL_RCC_OscConfig(&osc) != HAL_OK) {
    Error_Handler();
  }

  clk.ClockType =
      RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK | RCC_CLOCKTYPE_PCLK1 |
      RCC_CLOCKTYPE_PCLK2;
  clk.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  clk.AHBCLKDivider = RCC_SYSCLK_DIV1;
  clk.APB1CLKDivider = RCC_HCLK_DIV2;
  clk.APB2CLKDivider = RCC_HCLK_DIV1;
  if (HAL_RCC_ClockConfig(&clk, FLASH_LATENCY_2) != HAL_OK) {
    Error_Handler();
  }
}

static void Error_Handler(void) {
  __disable_irq();
  while (1) {
  }
}

