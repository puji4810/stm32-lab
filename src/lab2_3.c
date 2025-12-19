// #include "stm32f1xx.h"
// #include <stdint.h>

// // ============================================================================
// // Lab 2-3: 使用 LED_new.c 中的小灯板 (WS2812B)
// // 1. SysTick 控制 LED0 (Red), 间隔 2s
// // 2. TIM6 控制 LED1 (Green), 间隔 1s
// // 3. PA0 按键控制定时器启停
// // ============================================================================

// // WS2812B 引脚定义 (PA7)
// #define WS_GPIO GPIOA
// #define WS_PIN  (1U << 7)
// #define LED_COUNT 8

// // 按键定义 (PA0)
// #define KEY_PIN (1U << 0)

// // 全局状态
// volatile uint8_t led0_on = 0;
// volatile uint8_t led1_on = 0;
// volatile uint8_t need_refresh = 1; // 初始刷新一次
// volatile uint8_t timer_running = 0;

// // 简单的软件延时
// void delay_ms_soft(uint32_t ms) {
//     for (uint32_t i = 0; i < ms * 7200; i++) {
//         __NOP();
//     }
// }

// // ============================================================================
// // WS2812B 驱动代码 (移植自 LED_new.c)
// // ============================================================================

// __attribute__((always_inline)) 
// static inline void ws_write_0(void) {
//     // 0码：极短高电平 + 长低电平
//     WS_GPIO->BSRR = WS_PIN;
//     // T0H: 极短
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
//     // T1H: ~0.70us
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
//     __NOP(); __NOP(); __NOP(); __NOP(); __NOP();
//     __NOP(); __NOP(); __NOP(); __NOP(); __NOP();
// }

// static void ws_send_byte(uint8_t b) {
//     for (int i = 0; i < 8; i++) {
//         if (b & 0x80) ws_write_1();
//         else          ws_write_0();
//         b <<= 1;
//     }
// }

// static void ws_send_pixel(uint8_t r, uint8_t g, uint8_t b) {
//     // WS2812B 发送顺序: G -> R -> B
//     ws_send_byte(g);
//     ws_send_byte(r);
//     ws_send_byte(b);
// }

// static void ws_reset(void) {
//     WS_GPIO->BRR = WS_PIN;
//     delay_ms_soft(1); // > 50us
// }

// // ============================================================================
// // 中断服务函数
// // ============================================================================

// // SysTick: 1ms 中断
// void SysTick_Handler(void) {
//     static uint32_t tick_cnt = 0;
//     tick_cnt++;
//     if (tick_cnt >= 2000) { // 2s
//         tick_cnt = 0;
//         led0_on = !led0_on;
//         need_refresh = 1;
//     }
// }

// // TIM6: 1s 中断 (假设配置为 1s 触发一次)
// void TIM6_DAC_IRQHandler(void) {
//     if (TIM6->SR & TIM_SR_UIF) {
//         TIM6->SR &= ~TIM_SR_UIF;
//         led1_on = !led1_on;
//         need_refresh = 1;
//     }
// }

// // ============================================================================
// // 初始化函数
// // ============================================================================

// void SystemClock_Config(void) {
//     // 1. 开启 HSE
//     RCC->CR |= RCC_CR_HSEON;
//     while (!(RCC->CR & RCC_CR_HSERDY));

//     // 2. 配置 Flash
//     FLASH->ACR |= FLASH_ACR_PRFTBE | FLASH_ACR_LATENCY_2;

//     // 3. 配置总线分频
//     RCC->CFGR |= (uint32_t)(RCC_CFGR_HPRE_DIV1 | RCC_CFGR_PPRE2_DIV1 | RCC_CFGR_PPRE1_DIV2);

//     // 4. 配置 PLL (HSE * 9 = 72MHz)
//     RCC->CFGR &= (uint32_t)~(RCC_CFGR_PLLSRC | RCC_CFGR_PLLXTPRE | RCC_CFGR_PLLMULL);
//     RCC->CFGR |= (uint32_t)(RCC_CFGR_PLLSRC | RCC_CFGR_PLLMULL9);

//     // 5. 开启 PLL
//     RCC->CR |= RCC_CR_PLLON;
//     while (!(RCC->CR & RCC_CR_PLLRDY));

//     // 6. 切换系统时钟
//     RCC->CFGR &= (uint32_t)~(RCC_CFGR_SW);
//     RCC->CFGR |= (uint32_t)RCC_CFGR_SW_PLL;
//     while ((RCC->CFGR & (uint32_t)RCC_CFGR_SWS) != (uint32_t)0x08);
    
//     SystemCoreClockUpdate();
// }

// void GPIO_Init_All(void) {
//     // 使能 GPIOA 时钟
//     RCC->APB2ENR |= RCC_APB2ENR_IOPAEN;

//     // PA7: 推挽输出 (WS2812B)
//     GPIOA->CRL &= ~(GPIO_CRL_MODE7 | GPIO_CRL_CNF7);
//     GPIOA->CRL |= (0x3 << GPIO_CRL_MODE7_Pos); // Output 50MHz, Push-Pull

//     // PA0: 下拉输入 (Key)
//     GPIOA->CRL &= ~(GPIO_CRL_MODE0 | GPIO_CRL_CNF0);
//     GPIOA->CRL |= (0x2 << GPIO_CRL_CNF0_Pos); // Input with Pull-up/down
//     GPIOA->ODR &= ~GPIO_ODR_ODR0; // Pull-down
// }

// void Timer_Init(void) {
//     // 1. SysTick Init (1ms)
//     SysTick_Config(SystemCoreClock / 1000);
//     SysTick->CTRL &= ~SysTick_CTRL_ENABLE_Msk; // 先关闭

//     // 2. TIM6 Init (1s)
//     RCC->APB1ENR |= RCC_APB1ENR_TIM6EN;
//     // 72MHz / 7200 = 10kHz (0.1ms)
//     TIM6->PSC = 7199; 
//     // 10000 * 0.1ms = 1000ms = 1s
//     TIM6->ARR = 9999; 
//     TIM6->DIER |= TIM_DIER_UIE;
//     NVIC_EnableIRQ(TIM6_DAC_IRQn);
//     TIM6->CR1 &= ~TIM_CR1_CEN; // 先关闭
// }

// // ============================================================================
// // 主函数
// // ============================================================================

// int main(void) {
//     SystemInit();
//     SystemClock_Config();
//     GPIO_Init_All();
//     Timer_Init();
    
//     ws_reset();
    
//     // 初始状态：定时器关闭，LED 全灭
//     // 但为了能看到效果，我们先刷新一次全灭状态
//     // need_refresh 初始为 1
    
//     while (1) {
//         // 1. 处理按键
//         if (GPIOA->IDR & KEY_PIN) {
//             delay_ms_soft(20);
//             if (GPIOA->IDR & KEY_PIN) {
//                 timer_running = !timer_running;
                
//                 if (timer_running) {
//                     SysTick->CTRL |= SysTick_CTRL_ENABLE_Msk;
//                     TIM6->CR1 |= TIM_CR1_CEN;
//                 } else {
//                     SysTick->CTRL &= ~SysTick_CTRL_ENABLE_Msk;
//                     TIM6->CR1 &= ~TIM_CR1_CEN;

//                 }
                
//                 while (GPIOA->IDR & KEY_PIN); // 等待释放
//             }
//         }
        
//         // 2. 刷新 LED
//         if (need_refresh) {
//             need_refresh = 0;
            
//             // 关中断保护时序
//             __disable_irq();
            
//             // LED0: Red
//             if (led0_on) ws_send_pixel(50, 0, 0);
//             else         ws_send_pixel(0, 0, 0);
            
//             // LED1: Green
//             if (led1_on) ws_send_pixel(0, 50, 0);
//             else         ws_send_pixel(0, 0, 0);
            
//             // 其他 LED 灭
//             for (int i = 2; i < LED_COUNT; i++) {
//                 ws_send_pixel(0, 0, 0);
//             }
            
//             __enable_irq();
            
//             ws_reset(); // Reset 信号
//         }
//     }
// }
