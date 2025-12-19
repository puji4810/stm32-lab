// #include "stm32f1xx.h"
// #include <stdio.h>
// #include <unistd.h> // 必须包含，用于 _write

// // ============================================================================
// // 实验3：串口通讯与双机互联
// // 
// // 硬件连接：
// // 1. USART1 (PA9/PA10) -> USB转串口 (连接电脑)
// // 2. USART2 (PA2/PA3)  -> 用于双机互联 (板A的TX接板B的RX，GND共地)
// // 3. LED: R(PB5), G(PB0), B(PB1)
// //
// // 功能：
// // 1. 电脑通过串口1发送 '1'/'2'/'3' 给板子A。
// // 2. 板子A通过串口2转发给板子B。
// // 3. 板子B收到后控制对应的LED翻转，并通过串口1向它的电脑打印状态。
// // ============================================================================

// // LED 引脚定义
// #define LED_R_PIN (1 << 5) // PB5
// #define LED_G_PIN (1 << 0) // PB0
// #define LED_B_PIN (1 << 1) // PB1

// // 函数声明
// void Clock_Init(void);
// void GPIO_Init(void);
// void USART1_Init(void);
// void USART2_Init(void);
// void USART_SendByte(USART_TypeDef* USARTx, uint8_t data);
// void USART_SendString(USART_TypeDef* USARTx, char* str);

// int _write(int file, char *ptr, int len) {
//     for (int i = 0; i < len; i++) {
//         USART_SendByte(USART1, (uint8_t)ptr[i]);
//     }
//     return len;
// }

// int main(void) {
//     // 1. 系统初始化
//     SystemInit();
//     Clock_Init();
//     GPIO_Init();

//     for(int i=0; i<6000; i++) {
//         GPIOB->ODR ^= LED_R_PIN; // 红灯闪烁
//         for(int d=0; d<500000; d++); // 简单延时
//     }

//     USART1_Init();
//     USART2_Init();

//     // 测试直接发送，不依赖 printf
//     USART_SendString(USART1, "\r\n[DEBUG] UART1 Initialized directly.\r\n");

//     // 2. 初始状态：LED 全灭 (高电平灭)
//     GPIOB->BSRR = LED_R_PIN | LED_G_PIN | LED_B_PIN;

//     // 3. 打印欢迎信息
//     printf("\r\n============================================\r\n");
//     printf("STM32 UART Lab: Dual-Machine Interconnection\r\n");
//     printf("Commands:\r\n");
//     printf(" [1] Toggle Remote Red LED\r\n");
//     printf(" [2] Toggle Remote Green LED\r\n");
//     printf(" [3] Toggle Remote Blue LED\r\n");
//     printf("============================================\r\n");

//     while (1) {
//         // ---------------------------------------------------------
//         // 任务1：透传 (PC -> 主机 -> 从机)
//         // 检查 USART1 (连接PC) 是否收到数据
//         if (USART1->SR & USART_SR_RXNE) {
//             char ch = USART1->DR; // 读取数据
            
//             // 回显给 PC，方便看到自己输了什么
//             printf("PC Sent: %c\r\n", ch); 
            
//             // 通过 USART2 转发给从机 (双机互联接口)
//             USART_SendByte(USART2, ch);
//         }

//         // ---------------------------------------------------------
//         // 任务2：接收控制 (从机接收 -> 控制LED)
//         // 检查 USART2 (连接另一个板子) 是否收到数据
//         if (USART2->SR & USART_SR_RXNE) {
//             char cmd = USART2->DR; // 读取命令
            
//             // 在串口1打印收到的信息，方便调试
//             printf("RX from Other Board: [%c] -> ", cmd);

//             switch (cmd) {
//                 case '1':
//                     // 互斥模式：只亮红灯 (先熄灭绿和蓝)
//                     GPIOB->BSRR = LED_G_PIN | LED_B_PIN; // 置高(灭)
//                     GPIOB->BRR  = LED_R_PIN;             // 置低(亮)
//                     printf("Action: Red LED ON\r\n");
//                     break;
//                 case '2':
//                     // 互斥模式：只亮绿灯 (先熄灭红和蓝)
//                     GPIOB->BSRR = LED_R_PIN | LED_B_PIN; // 置高(灭)
//                     GPIOB->BRR  = LED_G_PIN;             // 置低(亮)
//                     printf("Action: Green LED ON\r\n");
//                     break;
//                 case '3':
//                     // 互斥模式：只亮蓝灯 (先熄灭红和绿)
//                     GPIOB->BSRR = LED_R_PIN | LED_G_PIN; // 置高(灭)
//                     GPIOB->BRR  = LED_B_PIN;             // 置低(亮)
//                     printf("Action: Blue LED ON\r\n");
//                     break;
//                 default:
//                     // 可选：按其他键熄灭所有
//                     GPIOB->BSRR = LED_R_PIN | LED_G_PIN | LED_B_PIN;
//                     printf("Action: All LEDs OFF\r\n");
//                     break;
//             }
//         }
//     }
// }

// // 时钟配置 (72MHz)
// void Clock_Init(void) {
//     RCC->CR |= RCC_CR_HSEON;
//     while (!(RCC->CR & RCC_CR_HSERDY));
//     FLASH->ACR |= FLASH_ACR_LATENCY_2;
//     RCC->CFGR |= RCC_CFGR_PLLSRC | RCC_CFGR_PLLMULL9;
//     RCC->CR |= RCC_CR_PLLON;
//     while (!(RCC->CR & RCC_CR_PLLRDY));
//     RCC->CFGR |= RCC_CFGR_SW_PLL;
//     while ((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_PLL);
    
//     // 使能外设时钟
//     RCC->APB2ENR |= RCC_APB2ENR_IOPAEN | RCC_APB2ENR_IOPBEN | RCC_APB2ENR_AFIOEN | RCC_APB2ENR_USART1EN;
//     RCC->APB1ENR |= RCC_APB1ENR_USART2EN; // USART2 在 APB1
// }

// // GPIO 初始化
// void GPIO_Init(void) {
//     // ---------------- LED (PB0, PB1, PB5) ----------------
//     // 配置为推挽输出 (Mode=0011=0x3)
//     GPIOB->CRL &= ~(0x0F << 0);  // PB0 清零
//     GPIOB->CRL |=  (0x03 << 0);  // PB0 推挽输出 50MHz
    
//     GPIOB->CRL &= ~(0x0F << 4);  // PB1 清零
//     GPIOB->CRL |=  (0x03 << 4);  // PB1 推挽输出 50MHz
    
//     GPIOB->CRL &= ~(0x0F << 20); // PB5 清零
//     GPIOB->CRL |=  (0x03 << 20); // PB5 推挽输出 50MHz

//     // ---------------- USART1 (PA9 TX, PA10 RX) ----------------
//     // PA9 TX: 复用推挽输出 (Mode=11, CNF=10 -> 0xB)
//     GPIOA->CRH &= ~(0x0F << 4);
//     GPIOA->CRH |=  (0x0B << 4);
    
//     // PA10 RX: 浮空输入 (Mode=00, CNF=01 -> 0x4)
//     GPIOA->CRH &= ~(0x0F << 8);
//     GPIOA->CRH |=  (0x04 << 8);

//     // ---------------- USART2 (PA2 TX, PA3 RX) ----------------
//     // PA2 TX: 复用推挽输出 (Mode=11, CNF=10 -> 0xB)
//     GPIOA->CRL &= ~(0x0F << 8);
//     GPIOA->CRL |=  (0x0B << 8);
    
//     // PA3 RX: 浮空输入 (Mode=00, CNF=01 -> 0x4)
//     GPIOA->CRL &= ~(0x0F << 12);
//     GPIOA->CRL |=  (0x04 << 12);
// }

// // USART1 初始化 (115200 baud @ 72MHz)
// void USART1_Init(void) {
//     // 波特率计算: 72000000 / 115200 = 625
//     USART1->BRR = 625;
//     // 使能 UE, TE, RE
//     USART1->CR1 = USART_CR1_UE | USART_CR1_TE | USART_CR1_RE;
// }

// // USART2 初始化 (9600 baud @ 36MHz)
// // 注意：USART2 挂载在 APB1 总线上，时钟是 36MHz
// void USART2_Init(void) {
//     // 波特率计算: 36000000 / 9600 = 3750
//     USART2->BRR = 3750;
//     // 使能 UE, TE, RE
//     USART2->CR1 = USART_CR1_UE | USART_CR1_TE | USART_CR1_RE;
// }

// // 发送一个字节
// void USART_SendByte(USART_TypeDef* USARTx, uint8_t data) {
//     USARTx->DR = data;
//     while (!(USARTx->SR & USART_SR_TXE)); // 等待发送寄存器为空
// }

// // 发送字符串
// void USART_SendString(USART_TypeDef* USARTx, char* str) {
//     while (*str) {
//         USART_SendByte(USARTx, *str++);
//     }
// }
