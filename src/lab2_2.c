// #include "stm32f1xx.h"

// // Lab 2-2: 使用基本定时器使LED发光，循环间隔为1S
// // LED: PB0 (Green)
// // Key: PA0 (Start/Stop)
// // Timer: TIM6 (Basic Timer)

// volatile uint8_t timer_running_2 = 0;

// // TIM6 中断服务函数
// // 注意：在 STM32F103ZE (High Density) 中，TIM6 和 DAC 共享中断向量
// void TIM6_DAC_IRQHandler(void) {
//     // 检查更新中断标志
//     if (TIM6->SR & TIM_SR_UIF) {
//         // 清除标志
//         TIM6->SR &= ~TIM_SR_UIF;
        
//         // 翻转 PB0
//         if (GPIOB->ODR & GPIO_ODR_ODR0) {
//             GPIOB->BSRR = GPIO_BSRR_BR0;
//         } else {
//             GPIOB->BSRR = GPIO_BSRR_BS0;
//         }
//     }
// }

// // 配置系统时钟为 72MHz (HSE = 8MHz)
// void SystemClock_Config(void) {
//     // 1. 开启 HSE
//     RCC->CR |= RCC_CR_HSEON;
//     while (!(RCC->CR & RCC_CR_HSERDY));

//     // 2. 配置 Flash 预取指和等待周期 (2 wait states for 72MHz)
//     FLASH->ACR |= FLASH_ACR_PRFTBE | FLASH_ACR_LATENCY_2;

//     // 3. 配置总线分频
//     // HCLK = SYSCLK (AHB prescaler = 1)
//     // PCLK2 = HCLK (APB2 prescaler = 1)
//     // PCLK1 = HCLK / 2 (APB1 prescaler = 2)
//     RCC->CFGR |= (uint32_t)(RCC_CFGR_HPRE_DIV1 | RCC_CFGR_PPRE2_DIV1 | RCC_CFGR_PPRE1_DIV2);

//     // 4. 配置 PLL
//     // PLL source = HSE, PLL MUL = 9 (8MHz * 9 = 72MHz)
//     RCC->CFGR &= (uint32_t)~(RCC_CFGR_PLLSRC | RCC_CFGR_PLLXTPRE | RCC_CFGR_PLLMULL);
//     RCC->CFGR |= (uint32_t)(RCC_CFGR_PLLSRC | RCC_CFGR_PLLMULL9);

//     // 5. 开启 PLL
//     RCC->CR |= RCC_CR_PLLON;
//     while (!(RCC->CR & RCC_CR_PLLRDY));

//     // 6. 选择 PLL 作为系统时钟源
//     RCC->CFGR &= (uint32_t)~(RCC_CFGR_SW);
//     RCC->CFGR |= (uint32_t)RCC_CFGR_SW_PLL;
//     while ((RCC->CFGR & (uint32_t)RCC_CFGR_SWS) != (uint32_t)0x08);
// }

// // 简单的软件延时用于消抖
// void delay_ms_soft_2(uint32_t ms) {
//     for (uint32_t i = 0; i < ms * 7200; i++) {
//         __NOP();
//     }
// }

// int main(void) {
//     SystemInit();
//     SystemClock_Config(); // 确保时钟为 72MHz

//     // 1. 使能时钟: GPIOA, GPIOB, TIM6 (APB1)
//     RCC->APB2ENR |= RCC_APB2ENR_IOPAEN | RCC_APB2ENR_IOPBEN;
//     RCC->APB1ENR |= RCC_APB1ENR_TIM6EN;

//     // 2. 配置 PB0 为推挽输出
//     GPIOB->CRL &= ~(GPIO_CRL_MODE0 | GPIO_CRL_CNF0);
//     GPIOB->CRL |= (0x3 << GPIO_CRL_MODE0_Pos);
//     GPIOB->BSRR = GPIO_BSRR_BS0; // Off

//     // 3. 配置 PA0 为下拉输入
//     GPIOA->CRL &= ~(GPIO_CRL_MODE0 | GPIO_CRL_CNF0);
//     GPIOA->CRL |= (0x2 << GPIO_CRL_CNF0_Pos);
//     GPIOA->ODR &= ~GPIO_ODR_ODR0;

//     // 4. 配置 TIM6
//     // 目标: 1s 间隔
//     // 时钟源: APB1 x 2 (如果 APB1 预分频 != 1). SystemCoreClock=72MHz, APB1=36MHz -> TIM CLK = 72MHz
//     // PSC = 7199 -> 计数频率 = 72MHz / 7200 = 10kHz (0.1ms)
//     // ARR = 9999 -> 周期 = 10000 * 0.1ms = 1000ms = 1s
//     TIM6->PSC = 7199;
//     TIM6->ARR = 9999;
    
//     // 使能更新中断
//     TIM6->DIER |= TIM_DIER_UIE;
    
//     // 配置 NVIC
//     NVIC_EnableIRQ(TIM6_DAC_IRQn);
    
//     // 初始状态停止 (CEN=0)
//     timer_running_2 = 0;

//     while (1) {
//         if (GPIOA->IDR & GPIO_IDR_IDR0) {
//             delay_ms_soft_2(20);
//             if (GPIOA->IDR & GPIO_IDR_IDR0) {
//                 timer_running_2 = !timer_running_2;
                
//                 if (timer_running_2) {
//                     // 启动定时器
//                     TIM6->CR1 |= TIM_CR1_CEN;
//                 } else {
//                     // 停止定时器
//                     TIM6->CR1 &= ~TIM_CR1_CEN;
//                 }

//                 while (GPIOA->IDR & GPIO_IDR_IDR0);
//             }
//         }
//     }
// }
