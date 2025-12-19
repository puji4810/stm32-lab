#include "stm32f1xx.h"

#include <stdint.h>
#include <stdio.h>

// ============================================================================
// Lab 4: ADC 采集与串口传输
// 1) 通过 ADC1 采集电位器电压 (J10 跳帽接上，VR -> PC1 / ADC1_IN11)
// 2) 通过 USART1 (PA9/PA10) 实时发送到电脑串口监视器
// 3) 上电/下载复位后闪一下 LED，然后保持熄灭
// ============================================================================

// RGB LED 引脚 (本板为低电平点亮，高电平熄灭)
#define LED_R_PIN (1U << 5) // PB5
#define LED_G_PIN (1U << 0) // PB0
#define LED_B_PIN (1U << 1) // PB1

static void clock_init_72mhz(void);
static void gpio_init(void);
static void led_all_off(void);
static void led_blink_once(uint32_t ms);
static void usart1_init(uint32_t baudrate);
static void usart1_send_string(const char *str);
static void adc1_init(void);
static uint16_t adc1_read_channel(uint8_t channel);
static void delay_ms(uint32_t ms);

int main(void) {
  SystemInit();
  clock_init_72mhz();
  SystemCoreClock = 72000000U;

  gpio_init();
  led_all_off();
  led_blink_once(100);

  usart1_init(115200);
  adc1_init();

  usart1_send_string("\r\n=== Lab4: ADC(PC1/CH11) -> USART1 ===\r\n");

  char buf[64];
  while (1) {
    const uint16_t raw = adc1_read_channel(11); // PC1 -> ADC1_IN11
    const uint32_t mv = (uint32_t)raw * 3300U / 4095U;

    // 避免 printf/sprintf 的浮点格式化依赖（很多裸机默认不开启）。
    (void)snprintf(buf, sizeof(buf), "ADC=%u, %lumV\r\n", (unsigned)raw,
                   (unsigned long)mv);
    usart1_send_string(buf);

    delay_ms(200);
  }
}

// 72MHz: HSE 8MHz * 9, APB1=36MHz, APB2=72MHz, ADC=12MHz (PCLK2/6)
static void clock_init_72mhz(void) {
  RCC->CR |= RCC_CR_HSEON;
  while ((RCC->CR & RCC_CR_HSERDY) == 0) {
  }

  FLASH->ACR &= ~FLASH_ACR_LATENCY;
  FLASH->ACR |= FLASH_ACR_LATENCY_2;

  RCC->CFGR &= ~(RCC_CFGR_HPRE | RCC_CFGR_PPRE1 | RCC_CFGR_PPRE2 |
                 RCC_CFGR_ADCPRE | RCC_CFGR_PLLSRC | RCC_CFGR_PLLXTPRE |
                 RCC_CFGR_PLLMULL);
  RCC->CFGR |= RCC_CFGR_PLLSRC | RCC_CFGR_PLLMULL9 | RCC_CFGR_PPRE1_DIV2 |
               RCC_CFGR_ADCPRE_DIV6;

  RCC->CR |= RCC_CR_PLLON;
  while ((RCC->CR & RCC_CR_PLLRDY) == 0) {
  }

  RCC->CFGR &= ~RCC_CFGR_SW;
  RCC->CFGR |= RCC_CFGR_SW_PLL;
  while ((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_PLL) {
  }

  RCC->APB2ENR |= RCC_APB2ENR_IOPAEN | RCC_APB2ENR_IOPBEN | RCC_APB2ENR_IOPCEN |
                  RCC_APB2ENR_AFIOEN | RCC_APB2ENR_USART1EN |
                  RCC_APB2ENR_ADC1EN;
}

static void gpio_init(void) {
  // ---------------- LED (PB0, PB1, PB5) ----------------
  // 推挽输出 2MHz: MODE=10, CNF=00 => 0x2
  GPIOB->CRL &= ~(0x0FU << (4U * 0U));
  GPIOB->CRL |= (0x02U << (4U * 0U));
  GPIOB->CRL &= ~(0x0FU << (4U * 1U));
  GPIOB->CRL |= (0x02U << (4U * 1U));
  GPIOB->CRL &= ~(0x0FU << (4U * 5U));
  GPIOB->CRL |= (0x02U << (4U * 5U));

  // ---------------- USART1 (PA9 TX, PA10 RX) ----------------
  // PA9: 复用推挽输出 50MHz => 0xB
  GPIOA->CRH &= ~(0x0FU << (4U * (9U - 8U)));
  GPIOA->CRH |= (0x0BU << (4U * (9U - 8U)));
  // PA10: 浮空输入 => 0x4
  GPIOA->CRH &= ~(0x0FU << (4U * (10U - 8U)));
  GPIOA->CRH |= (0x04U << (4U * (10U - 8U)));

  // ---------------- ADC1 (PC1 / CH11) ----------------
  // 模拟输入: MODE=00, CNF=00 => 0x0
  GPIOC->CRL &= ~(0x0FU << (4U * 1U));
}

static void led_all_off(void) {
  GPIOB->BSRR = LED_R_PIN | LED_G_PIN | LED_B_PIN; // 高电平：灭
}

static void led_blink_once(uint32_t ms) {
  GPIOB->BRR = LED_R_PIN; // 低电平：亮
  delay_ms(ms);
  GPIOB->BSRR = LED_R_PIN; // 灭
}

static void usart1_init(uint32_t baudrate) {
  // APB2=SystemCoreClock(72MHz). BRR(16x 过采样) = PCLK/baud
  const uint32_t pclk2 = SystemCoreClock;
  USART1->BRR = (pclk2 + baudrate / 2U) / baudrate;

  USART1->CR1 = USART_CR1_UE | USART_CR1_TE;
}

static void usart1_send_string(const char *str) {
  while (*str) {
    while ((USART1->SR & USART_SR_TXE) == 0) {
    }
    USART1->DR = (uint16_t)(*str++);
  }
}

static void adc1_init(void) {
  // 规则序列长度：1 次转换
  ADC1->SQR1 &= ~ADC_SQR1_L;

  // 单次转换、软件触发
  ADC1->CR2 &= ~(ADC_CR2_CONT | ADC_CR2_EXTSEL);
  ADC1->CR2 |= ADC_CR2_EXTTRIG | ADC_CR2_EXTSEL; // EXTSEL=111: SWSTART

  // 上电
  ADC1->CR2 |= ADC_CR2_ADON;
  for (volatile uint32_t i = 0; i < 1000U; i++) {
    __NOP();
  }

  // 复位校准
  ADC1->CR2 |= ADC_CR2_RSTCAL;
  while ((ADC1->CR2 & ADC_CR2_RSTCAL) != 0) {
  }
  // 校准
  ADC1->CR2 |= ADC_CR2_CAL;
  while ((ADC1->CR2 & ADC_CR2_CAL) != 0) {
  }
}

static uint16_t adc1_read_channel(uint8_t channel) {
  // 采样时间设置：对电位器/高阻输入更稳，选 239.5 cycles
  if (channel <= 9U) {
    const uint32_t shift = 3U * channel;
    ADC1->SMPR2 &= ~(0x7U << shift);
    ADC1->SMPR2 |= (0x7U << shift);
  } else {
    const uint32_t shift = 3U * (channel - 10U);
    ADC1->SMPR1 &= ~(0x7U << shift);
    ADC1->SMPR1 |= (0x7U << shift);
  }

  ADC1->SQR3 = (uint32_t)channel;

  // 启动转换
  ADC1->SR &= ~ADC_SR_EOC;
  ADC1->CR2 |= ADC_CR2_SWSTART;

  while ((ADC1->SR & ADC_SR_EOC) == 0) {
  }

  return (uint16_t)ADC1->DR;
}

static void delay_ms(uint32_t ms) {
  SysTick->LOAD = SystemCoreClock / 1000U - 1U;
  SysTick->VAL = 0U;
  SysTick->CTRL = SysTick_CTRL_CLKSOURCE_Msk | SysTick_CTRL_ENABLE_Msk;

  for (uint32_t i = 0; i < ms; i++) {
    while ((SysTick->CTRL & SysTick_CTRL_COUNTFLAG_Msk) == 0) {
    }
  }

  SysTick->CTRL = 0U;
}
