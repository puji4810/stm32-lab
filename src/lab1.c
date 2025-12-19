// #include "stm32f1xx.h"
// #include <stdint.h>

// // 定义引脚
// #define LED_PIN       (1U << 0)   // PB0 (LED_G)
// #define KEY_START_PIN (1U << 0)   // PA0 (KEY1)
// #define KEY_STOP_PIN  (1U << 13)  // PC13 (KEY2)

// // 学号尾数 12 -> N=2
// #define BLINK_COUNT   12

// // 全局标志位：停止键是否已“解除保险”
// // 只有检测到 PC13 为高电平（释放状态）后，才允许触发停止
// // 这能防止 PC13 上电初始为低电平（卡死或干扰）导致立即停止
// static uint8_t g_stop_key_armed = 0;

// // 函数声明
// void clock_init(void);
// void gpio_init(void);
// void delay_ms(uint32_t ms);
// uint8_t delay_with_stop_check(uint32_t ms);

// int main(void) {
//     // 初始化系统时钟
//     SystemInit();
//     // 强制更新 SystemCoreClock 为 72MHz，确保 SysTick 延时准确
//     SystemCoreClock = 72000000;
    
//     // 初始化外设时钟
//     clock_init();
//     // 初始化GPIO
//     gpio_init();

//     while (1) {
//         // 检测启动按键 (PA0)，参考LED.c配置为上拉输入，低电平有效
//         if ((GPIOA->IDR & KEY_START_PIN) == 0) {
//             delay_ms(20); // 消抖
//             if ((GPIOA->IDR & KEY_START_PIN) == 0) {
//                 // 等待按键释放
//                 while ((GPIOA->IDR & KEY_START_PIN) == 0);

//                 // 重置停止键保险：必须先检测到松开（高电平）才能生效
//                 g_stop_key_armed = 0;

//                 // 开始循环亮灭 N 次
//                 for (int i = 0; i < BLINK_COUNT; i++) {
//                     // 1. 点亮 LED (PB0 输出低电平)
//                     GPIOB->BRR = LED_PIN;

//                     // 延时 1 秒，期间检测停止键
//                     if (delay_with_stop_check(1000)) {
//                         GPIOB->BSRR = LED_PIN; // 立即熄灭
//                         break; // 退出循环
//                     }

//                     // 2. 熄灭 LED (PB0 输出高电平)
//                     GPIOB->BSRR = LED_PIN;

//                     // 延时 1 秒，期间检测停止键
//                     if (delay_with_stop_check(1000)) {
//                         break; // 退出循环
//                     }
//                 }
//                 // 确保循环结束后 LED 是熄灭状态
//                 GPIOB->BSRR = LED_PIN;
//             }
//         }

//         // 检测停止按键 (PC13)，低电平有效
//         // 虽然在延时函数中已经检测，但在空闲状态下按下也应确保熄灭
//         if ((GPIOC->IDR & KEY_STOP_PIN) == 0) {
//             GPIOB->BSRR = LED_PIN; // 熄灭 LED
//         }
//     }
// }

// // 使能 GPIO 时钟
// void clock_init(void) {
//     // 使能 GPIOA, GPIOB, GPIOC 时钟
//     RCC->APB2ENR |= RCC_APB2ENR_IOPAEN | RCC_APB2ENR_IOPBEN | RCC_APB2ENR_IOPCEN;
// }

// // GPIO 初始化
// void gpio_init(void) {
//     // 1. 初始化 LED (PB0) -> 推挽输出
//     // 清除 PB0 配置位 (CRL[3:0])
//     GPIOB->CRL &= ~(0x0F << 0);
//     // 设置为: MODE=10 (2MHz输出), CNF=00 (通用推挽) -> 0x02
//     GPIOB->CRL |= (0x02 << 0);
//     // 初始状态熄灭 (置高)
//     GPIOB->BSRR = LED_PIN;

//     // 2. 初始化 启动按键 (PA0) -> 上拉输入 (参考 LED.c)
//     // 清除 PA0 配置位 (CRL[3:0])
//     GPIOA->CRL &= ~(0x0F << 0);
//     // 设置为: MODE=00 (输入), CNF=10 (上拉/下拉) -> 0x08
//     GPIOA->CRL |= (0x08 << 0);
//     // ODR 置 1 -> 上拉
//     GPIOA->ODR |= KEY_START_PIN;

//     // 3. 初始化 停止按键 (PC13) -> 上拉输入
//     // PC13 在 CRH 寄存器 (Pin 13 对应 CRH[23:20])
//     GPIOC->CRH &= ~(0x0F << 20);
//     // 设置为: MODE=00 (输入), CNF=10 (上拉/下拉) -> 0x08
//     GPIOC->CRH |= (0x08 << 20);
//     // ODR 置 1 -> 上拉
//     GPIOC->ODR |= KEY_STOP_PIN;
// }

// // 普通毫秒延时 (用于消抖)
// void delay_ms(uint32_t ms) {
//     // 激进的软件延时，不依赖 SysTick，确保能看清
//     for (uint32_t i = 0; i < ms; i++) {
//         for (volatile uint32_t j = 0; j < 10000; j++) {
//             __NOP();
//         }
//     }
// }

// // 带停止检测的延时函数
// // 返回值: 1 表示检测到停止键按下, 0 表示延时完成
// uint8_t delay_with_stop_check(uint32_t ms) {
//     // 调整软件延时参数，10000 -> 2000，加快速度
//     // 同时也恢复停止键检测，并增加简单的滤波防止误触
//     uint32_t stop_filter = 0; // 使用 uint32_t 防止溢出
    
//     for (uint32_t i = 0; i < ms; i++) {
//         for (volatile uint32_t j = 0; j < 200; j++) {
//             // 1. 检查是否可以解除保险 (检测到高电平)
//             if ((GPIOC->IDR & KEY_STOP_PIN) != 0) {
//                 g_stop_key_armed = 1; // 键已松开，允许后续触发停止
//                 stop_filter = 0;      // 重置滤波计数
//             }
//             // 2. 如果已解除保险，则检测按下 (低电平)
//             else if (g_stop_key_armed) {
//                 stop_filter++;
//                 // 滤波阈值 500，防止抖动
//                 if (stop_filter > 500) {
//                     return 1; // 返回停止信号
//                 }
//             }
//         }
//     }
//     return 0; // 正常结束
// }
