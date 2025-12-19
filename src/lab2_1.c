// #include "stm32f1xx.h"

// // Lab 2-1: 使用系统定时器使LED发光，循环间隔为2S
// // LED: PB0 (Green)
// // Key: PA0 (Start/Stop)

// volatile uint32_t msTicks = 0;
// volatile uint8_t timer_running = 0;

// // SysTick 中断服务函数
// void SysTick_Handler(void) {
//     msTicks++;
//     // 2秒间隔 (2000ms)
//     if (msTicks >= 2000) {
//         msTicks = 0;
//         // 翻转 PB0
//         if (GPIOB->ODR & GPIO_ODR_ODR0) {
//             GPIOB->BSRR = GPIO_BSRR_BR0; // Reset (Low)
//         } else {
//             GPIOB->BSRR = GPIO_BSRR_BS0; // Set (High)
//         }
//     }
// }

// // 简单的软件延时用于消抖
// void delay_ms_soft(uint32_t ms) {
//     // 粗略估算，72MHz下循环次数
//     for (uint32_t i = 0; i < ms * 7200; i++) {
//         __NOP();
//     }
// }

// int main(void) {
//     // 1. 初始化系统时钟 (SystemInit 由启动文件调用)
//     SystemInit();

//     // 2. 使能 GPIOA 和 GPIOB 时钟
//     RCC->APB2ENR |= RCC_APB2ENR_IOPAEN | RCC_APB2ENR_IOPBEN;

//     // 3. 配置 PB0 为推挽输出 (LED)
//     // Mode: Output 50MHz (11), CNF: Push-Pull (00) -> 0x3
//     GPIOB->CRL &= ~(GPIO_CRL_MODE0 | GPIO_CRL_CNF0);
//     GPIOB->CRL |= (0x3 << GPIO_CRL_MODE0_Pos);
    
//     // 初始状态关闭 LED (假设低电平点亮，则置高关闭)
//     GPIOB->BSRR = GPIO_BSRR_BS0; 

//     // 4. 配置 PA0 为下拉输入 (KEY1)
//     // Mode: Input (00), CNF: Pull-up/down (10) -> 0x8
//     GPIOA->CRL &= ~(GPIO_CRL_MODE0 | GPIO_CRL_CNF0);
//     GPIOA->CRL |= (0x2 << GPIO_CRL_CNF0_Pos); 
//     GPIOA->ODR &= ~GPIO_ODR_ODR0; // ODR=0 -> Pull-down

//     // 5. 配置 SysTick
//     // SystemCoreClock 通常为 72MHz
//     // 配置为 1ms 中断
//     if (SysTick_Config(SystemCoreClock / 1000)) {
//         while (1); // Error
//     }
    
//     // 初始状态停止定时器
//     SysTick->CTRL &= ~SysTick_CTRL_ENABLE_Msk;
//     timer_running = 0;

//     while (1) {
//         // 检测按键 PA0 (高电平有效)
//         if (GPIOA->IDR & GPIO_IDR_IDR0) {
//             delay_ms_soft(20); // 消抖
//             if (GPIOA->IDR & GPIO_IDR_IDR0) {
//                 // 切换运行状态
//                 timer_running = !timer_running;
                
//                 if (timer_running) {
//                     // 启动 SysTick
//                     SysTick->CTRL |= SysTick_CTRL_ENABLE_Msk;
//                 } else {
//                     // 停止 SysTick
//                     SysTick->CTRL &= ~SysTick_CTRL_ENABLE_Msk;
//                 }

//                 // 等待按键释放
//                 while (GPIOA->IDR & GPIO_IDR_IDR0);
//             }
//         }
//     }
// }
