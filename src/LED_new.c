// #include "stm32f1xx.h"
// #include <stdint.h>
// #include <string.h>

// // ============================================================================
// // WS2812B 使用简单 GPIO 位操作驱动
// // PA7 作为数据输出
// // ============================================================================

// #define WS_GPIO GPIOA
// #define WS_PIN  (1U << 7)

// #define LED_COUNT 8

// static void clock_init(void);
// static void gpio_init(void);
// static void delay_ms(uint32_t ms);
// static void ws_send_byte(uint8_t b);
// static void ws_send_pixel(uint8_t r, uint8_t g, uint8_t b);
// static void ws_reset(void);

// int main(void) {
//     SystemInit();
//     clock_init();
//     gpio_init();
    
//     // 初始复位
//     ws_reset();
//     delay_ms(10);
    
//     // 彩虹色数组 (亮度适中)
//     uint8_t colors[8][3] = {
//         {50, 0,  0 },   // 红
//         {50, 25, 0 },   // 橙
//         {50, 50, 0 },   // 黄
//         {0,  50, 0 },   // 绿
//         {0,  50, 50},   // 青
//         {0,  0,  50},   // 蓝
//         {25, 0,  50},   // 紫
//         {50, 0,  25}    // 粉
//     };
    
//     uint8_t offset = 0;
    
//     while (1) {
//         // 发送8个LED的颜色，实现跑马灯效果
//         for (int i = 0; i < LED_COUNT; i++) {
//             uint8_t idx = (i + offset) % LED_COUNT;
//             ws_send_pixel(colors[idx][0], colors[idx][1], colors[idx][2]);
//         }
//         ws_reset();
        
//         offset++;
//         if (offset >= LED_COUNT) offset = 0;
        
//         delay_ms(200);  // 200ms 切换一次
//     }
// }

// static void clock_init(void) {
//     // 配置系统时钟为 72MHz (使用 HSE 8MHz + PLL x9)
//     RCC->CR |= RCC_CR_HSEON;
//     while (!(RCC->CR & RCC_CR_HSERDY));
    
//     // Flash 等待周期 = 2 (72MHz 需要)
//     FLASH->ACR |= FLASH_ACR_LATENCY_2;
    
//     // PLL: HSE, x9 = 72MHz
//     RCC->CFGR |= RCC_CFGR_PLLSRC | RCC_CFGR_PLLMULL9;
    
//     // 使能 PLL
//     RCC->CR |= RCC_CR_PLLON;
//     while (!(RCC->CR & RCC_CR_PLLRDY));
    
//     // 切换到 PLL 作为系统时钟
//     RCC->CFGR |= RCC_CFGR_SW_PLL;
//     while ((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_PLL);
    
//     // 更新 SystemCoreClock 变量
//     SystemCoreClockUpdate();
    
//     // 使能 GPIOA 时钟
//     RCC->APB2ENR |= RCC_APB2ENR_IOPAEN;
// }

// static void gpio_init(void) {
//     // PA7 推挽输出 50MHz
//     GPIOA->CRL &= ~(0x0F << 28);
//     GPIOA->CRL |=  (0x03 << 28);  // MODE=11, CNF=00
//     GPIOA->BRR = WS_PIN;
// }

// static void delay_ms(uint32_t ms) {
//     SysTick->LOAD = SystemCoreClock / 1000 - 1;
//     SysTick->VAL  = 0;
//     SysTick->CTRL = SysTick_CTRL_CLKSOURCE_Msk | SysTick_CTRL_ENABLE_Msk;
//     for (uint32_t i = 0; i < ms; i++) {
//         while ((SysTick->CTRL & SysTick_CTRL_COUNTFLAG_Msk) == 0);
//     }
//     SysTick->CTRL = 0;
// }

// // 使用内联汇编精确控制时序
// // 72MHz: 1 cycle = 13.89ns
// // 全白问题 = T0H 太长，被误认为是 1
// // 解决方案：极度缩短 T0H

// __attribute__((always_inline)) 
// static inline void ws_write_0(void) {
//     // 0码：极短高电平 + 长低电平
//     WS_GPIO->BSRR = WS_PIN;
//     // T0H: 极短 (~0.2us = 14 cycles，只用10个NOP)
//     __NOP(); __NOP(); __NOP(); __NOP(); __NOP();
//     __NOP(); __NOP(); __NOP(); __NOP(); __NOP();
//     WS_GPIO->BRR = WS_PIN;
//     // T0L: ~1.0us
//     __NOP(); __NOP(); __NOP(); __NOP(); __NOP();
//     __NOP(); __NOP(); __NOP(); __NOP(); __NOP();
//     __NOP(); __NOP(); __NOP(); __NOP(); __NOP();
//     __NOP(); __NOP(); __NOP(); __NOP(); __NOP();
//     __NOP(); __NOP(); __NOP(); __NOP(); __NOP();
//     __NOP(); __NOP(); __NOP(); __NOP(); __NOP();
//     __NOP(); __NOP(); __NOP(); __NOP(); __NOP();
//     __NOP(); __NOP(); __NOP(); __NOP(); __NOP();
//     __NOP(); __NOP(); __NOP(); __NOP(); __NOP();
//     __NOP(); __NOP(); __NOP(); __NOP(); __NOP();
//     __NOP(); __NOP(); __NOP(); __NOP(); __NOP();
//     __NOP(); __NOP(); __NOP(); __NOP(); __NOP();
//     __NOP(); __NOP(); __NOP(); __NOP(); __NOP();
//     __NOP(); __NOP(); __NOP(); __NOP(); __NOP();
// }

// __attribute__((always_inline))
// static inline void ws_write_1(void) {
//     // 1码：长高电平 + 短低电平
//     WS_GPIO->BSRR = WS_PIN;
//     // T1H: ~0.70us (约50个NOP)
//     __NOP(); __NOP(); __NOP(); __NOP(); __NOP();
//     __NOP(); __NOP(); __NOP(); __NOP(); __NOP();
//     __NOP(); __NOP(); __NOP(); __NOP(); __NOP();
//     __NOP(); __NOP(); __NOP(); __NOP(); __NOP();
//     __NOP(); __NOP(); __NOP(); __NOP(); __NOP();
//     __NOP(); __NOP(); __NOP(); __NOP(); __NOP();
//     __NOP(); __NOP(); __NOP(); __NOP(); __NOP();
//     __NOP(); __NOP(); __NOP(); __NOP(); __NOP();
//     __NOP(); __NOP(); __NOP(); __NOP(); __NOP();
//     __NOP(); __NOP(); __NOP(); __NOP(); __NOP();
//     WS_GPIO->BRR = WS_PIN;
//     // T1L: ~0.60us
//     __NOP(); __NOP(); __NOP(); __NOP(); __NOP();
//     __NOP(); __NOP(); __NOP(); __NOP(); __NOP();
//     __NOP(); __NOP(); __NOP(); __NOP(); __NOP();
//     __NOP(); __NOP(); __NOP(); __NOP(); __NOP();
//     __NOP(); __NOP(); __NOP(); __NOP(); __NOP();
//     __NOP(); __NOP(); __NOP(); __NOP(); __NOP();
//     __NOP(); __NOP(); __NOP(); __NOP(); __NOP();
//     __NOP(); __NOP(); __NOP(); __NOP(); __NOP();
// }

// static void ws_send_byte(uint8_t b) {
//     __disable_irq();
//     for (int i = 7; i >= 0; i--) {
//         if (b & (1 << i)) {
//             ws_write_1();
//         } else {
//             ws_write_0();
//         }
//     }
//     __enable_irq();
// }

// // WS2812B 使用 GRB 顺序
// static void ws_send_pixel(uint8_t r, uint8_t g, uint8_t b) {
//     __disable_irq();
//     // G
//     for (int i = 7; i >= 0; i--) {
//         if (g & (1 << i)) ws_write_1(); else ws_write_0();
//     }
//     // R
//     for (int i = 7; i >= 0; i--) {
//         if (r & (1 << i)) ws_write_1(); else ws_write_0();
//     }
//     // B
//     for (int i = 7; i >= 0; i--) {
//         if (b & (1 << i)) ws_write_1(); else ws_write_0();
//     }
//     __enable_irq();
// }

// static void ws_reset(void) {
//     WS_GPIO->BRR = WS_PIN;
//     delay_ms(1);
// }

