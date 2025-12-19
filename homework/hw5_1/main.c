#include "../common/bsp.h"
#include "../common/uart.h"

#include "stm32f1xx_hal_adc.h"

#include <stdint.h>
#include <stdio.h>

// 作业5-1：
// 通过 ADC 采样外部电压，但转换不稳定时：
// 进行 12 次采样，去掉最大值和最小值后，对剩余 10 次求平均（除以10）。
//
// 默认采样通道：ADC1_IN11 (PC1) —— 对应板上电位器/外部模拟输入之一。

static ADC_HandleTypeDef hadc1;

static void adc1_init_ch11(void) {
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_ADC1_CLK_ENABLE();

  // PC1 analog
  GPIO_InitTypeDef gpio = {0};
  gpio.Pin = GPIO_PIN_1;
  gpio.Mode = GPIO_MODE_ANALOG;
  HAL_GPIO_Init(GPIOC, &gpio);

  hadc1.Instance = ADC1;
  hadc1.Init.ScanConvMode = ADC_SCAN_DISABLE;
  hadc1.Init.ContinuousConvMode = DISABLE;
  hadc1.Init.DiscontinuousConvMode = DISABLE;
  hadc1.Init.ExternalTrigConv = ADC_SOFTWARE_START;
  hadc1.Init.DataAlign = ADC_DATAALIGN_RIGHT;
  hadc1.Init.NbrOfConversion = 1;
  if (HAL_ADC_Init(&hadc1) != HAL_OK) {
    while (1) {
    }
  }

  ADC_ChannelConfTypeDef sConfig = {0};
  sConfig.Channel = ADC_CHANNEL_11;
  sConfig.Rank = ADC_REGULAR_RANK_1;
  // 采样时间拉长一些，提升稳定性（尤其是电位器/高阻输入）
  sConfig.SamplingTime = ADC_SAMPLETIME_239CYCLES_5;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK) {
    while (1) {
    }
  }

  // 使能 ADC 并校准
  if (HAL_ADCEx_Calibration_Start(&hadc1) != HAL_OK) {
    while (1) {
    }
  }
}

static uint16_t adc1_read_once(void) {
  if (HAL_ADC_Start(&hadc1) != HAL_OK) {
    return 0;
  }
  if (HAL_ADC_PollForConversion(&hadc1, 10) != HAL_OK) {
    (void)HAL_ADC_Stop(&hadc1);
    return 0;
  }
  const uint16_t v = (uint16_t)HAL_ADC_GetValue(&hadc1);
  (void)HAL_ADC_Stop(&hadc1);
  return v;
}

static uint16_t adc1_read_filtered_12_drop2(void) {
  uint32_t sum = 0;
  uint16_t minv = 0xFFFF;
  uint16_t maxv = 0;

  for (uint32_t i = 0; i < 12; i++) {
    const uint16_t v = adc1_read_once();
    sum += v;
    if (v < minv) {
      minv = v;
    }
    if (v > maxv) {
      maxv = v;
    }
    HAL_Delay(2);
  }

  sum -= minv;
  sum -= maxv;
  return (uint16_t)(sum / 10U);
}

int main(void) {
  BSP_Init();
  BSP_LED_AllOff();

  BSP_UART1_Init(115200);
  BSP_UART_SendString(&huart1,
                      "\r\n[HW5-1] ADC filtered sampling: 12 samples, drop "
                      "min/max, avg of 10\r\n",
                      1000);

  adc1_init_ch11();

  char line[96];
  while (1) {
    const uint16_t raw = adc1_read_once();
    const uint16_t avg = adc1_read_filtered_12_drop2();

    const uint32_t raw_mv = (uint32_t)raw * 3300U / 4095U;
    const uint32_t avg_mv = (uint32_t)avg * 3300U / 4095U;

    (void)snprintf(line, sizeof(line), "RAW=%u(%lumV)  AVG=%u(%lumV)\r\n",
                   (unsigned)raw, (unsigned long)raw_mv, (unsigned)avg,
                   (unsigned long)avg_mv);
    (void)BSP_UART_SendString(&huart1, line, 1000);

    HAL_Delay(200);
  }
}

