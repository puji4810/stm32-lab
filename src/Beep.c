// #include "stm32f1xx.h"
// #include <stdint.h>

// // 蜂鸣器引脚定义（本板 BEEP 接在 PA8）
// #define BUZZER_GPIO GPIOA
// #define BUZZER_PIN  (1U << 8) // PA8

// // 函数声明
// void delay_ms(uint32_t ms);
// void GPIO_Init(void);
// void UART_Init(void);
// void UART_SendChar(char c);
// void UART_SendString(const char *str);
// void Buzzer_On(void);
// void Buzzer_Off(void);
// void Buzzer_Beep(uint32_t duration_ms);

// int main(void) {
//   // 系统初始化
//   SystemInit();

//   // 初始化GPIO
//   GPIO_Init();

//   // 初始化UART（用于调试输出）
//   UART_Init();

//   // 打印启动信息
//   UART_SendString("野火指南者STM32蜂鸣器测试程序启动!\r\n");

//   // 主循环
//   while (1) {
//     // 测试1：长鸣
//     UART_SendString("蜂鸣器长鸣1秒...\r\n");
//     Buzzer_On();
//     delay_ms(1000);
//     Buzzer_Off();
//     delay_ms(1000);

//     // 测试2：短鸣3次
//     UART_SendString("蜂鸣器短鸣3次...\r\n");
//     for (int i = 0; i < 3; i++) {
//       Buzzer_Beep(200); // 短鸣200ms
//       delay_ms(300);    // 间隔300ms
//     }
//     delay_ms(1000);

//     // 测试3：不同频率的蜂鸣（通过快速开关实现）
//     UART_SendString("蜂鸣器不同频率测试...\r\n");
//     // 高频蜂鸣
//     for (int i = 0; i < 50; i++) {
//       Buzzer_On();
//       delay_ms(5);
//       Buzzer_Off();
//       delay_ms(5);
//     }
//     delay_ms(500);

//     // 低频蜂鸣
//     for (int i = 0; i < 10; i++) {
//       Buzzer_On();
//       delay_ms(50);
//       Buzzer_Off();
//       delay_ms(50);
//     }
//     delay_ms(1000);

//     // 测试4：SOS信号（... --- ...）
//     UART_SendString("蜂鸣器SOS信号...\r\n");
//     // 短音3次
//     for (int i = 0; i < 3; i++) {
//       Buzzer_Beep(200);
//       delay_ms(200);
//     }
//     delay_ms(300);

//     // 长音3次
//     for (int i = 0; i < 3; i++) {
//       Buzzer_Beep(600);
//       delay_ms(200);
//     }
//     delay_ms(300);

//     // 短音3次
//     for (int i = 0; i < 3; i++) {
//       Buzzer_Beep(200);
//       delay_ms(200);
//     }

//     delay_ms(2000); // 等待2秒后重新开始
//   }
// }

// // GPIO初始化函数
// void GPIO_Init(void) {
//   // 使能 GPIOA 时钟（蜂鸣器在 PA8）
//   RCC->APB2ENR |= RCC_APB2ENR_IOPAEN;

//   // 配置 PA8 为推挽输出，最大速度 2MHz
//   BUZZER_GPIO->CRH &= ~(0x0F << (4 * (8 - 8)));    // 清除 PA8 配置
//   BUZZER_GPIO->CRH |= (0x02 << (4 * (8 - 8)));     // 输出模式，2MHz
//   BUZZER_GPIO->CRH |= (0x00 << (4 * (8 - 8) + 2)); // 通用推挽输出

//   // 初始状态：蜂鸣器关闭
//   Buzzer_Off();
// }

// // UART初始化函数（使用USART1，PA9/PA10）
// void UART_Init(void) {
//   // 使能GPIOA和USART1时钟
//   RCC->APB2ENR |= RCC_APB2ENR_IOPAEN | RCC_APB2ENR_USART1EN;

//   // 配置PA9为推挽输出（TX）
//   GPIOA->CRH &= ~(0x0F << (4 * (9 - 8))); // 清除PA9配置
//   GPIOA->CRH |= (0x0A << (4 * (9 - 8)));  // 复用功能输出，最大速度2MHz

//   // 配置PA10为输入（RX）
//   GPIOA->CRH &= ~(0x0F << (4 * (10 - 8))); // 清除PA10配置
//   GPIOA->CRH |= (0x04 << (4 * (10 - 8)));  // 输入模式，浮空输入

//   // 配置USART1
//   USART1->BRR = 0x271;                        // 72MHz / 115200 = 625 ≈ 0x0271
//   USART1->CR1 |= USART_CR1_TE | USART_CR1_RE; // 使能发送和接收
//   USART1->CR1 |= USART_CR1_UE;                // 使能USART1
// }

// // UART发送字符函数
// void UART_SendChar(char c) {
//   while (!(USART1->SR & USART_SR_TXE))
//     ; // 等待发送缓冲区空
//   USART1->DR = c;
// }

// // UART发送字符串函数
// void UART_SendString(const char *str) {
//   while (*str) {
//     UART_SendChar(*str++);
//   }
// }

// // 蜂鸣器开启函数
// void Buzzer_On(void) {
//   BUZZER_GPIO->BSRR = BUZZER_PIN; // 置高 PA8
// }

// // 蜂鸣器关闭函数
// void Buzzer_Off(void) {
//   BUZZER_GPIO->BSRR = (BUZZER_PIN << 16); // 复位 PA8
// }

// // 蜂鸣器鸣叫指定时间函数
// void Buzzer_Beep(uint32_t duration_ms) {
//   Buzzer_On();
//   delay_ms(duration_ms);
//   Buzzer_Off();
// }

// // 简单的延时函数（基于SysTick）
// void delay_ms(uint32_t ms) {
//   // 配置SysTick为1ms中断一次
//   SysTick_Config(SystemCoreClock / 1000);

//   uint32_t start = SysTick->VAL;
//   uint32_t ticks = ms * (SystemCoreClock / 1000);

//   while ((start - SysTick->VAL) < ticks)
//     ;
// }
