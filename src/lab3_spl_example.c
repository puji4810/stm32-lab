#include "stm32f1xx.h"
#include <stdio.h>

// ============================================================================
// SPL 库版本：时钟初始化和 GPIO 配置
// ============================================================================

/**
 * @brief 时钟初始化 (72MHz)
 * 使用 SPL 库函数替代寄存器直接操作
 */
void Clock_Init(void) {
    // ==================== 步骤 1: 开启 HSE ====================
    RCC_HSEConfig(RCC_HSE_ON);
    if (RCC_WaitForHSEStartUp() == ERROR) {
        // HSE 启动失败处理
        while (1);
    }

    // ==================== 步骤 2: 配置 Flash ====================
    FLASH_PrefetchBufferCmd(FLASH_PrefetchBuffer_Enable);
    FLASH_SetLatency(FLASH_Latency_2);

    // ==================== 步骤 3: 配置总线分频 ====================
    RCC_HCLKConfig(RCC_SYSCLK_Div1);      // AHB  ÷1 → 72MHz
    RCC_PCLK2Config(RCC_HCLK_Div1);       // APB2 ÷1 → 72MHz
    RCC_PCLK1Config(RCC_HCLK_Div2);       // APB1 ÷2 → 36MHz

    // ==================== 步骤 4: 配置 PLL ====================
    RCC_PLLConfig(RCC_PLLSource_HSE, RCC_PLLMul_9);  // HSE ×9 = 72MHz

    // ==================== 步骤 5: 开启 PLL ====================
    RCC_PLLCmd(ENABLE);
    while (RCC_GetFlagStatus(RCC_FLAG_PLLRDY) == RESET);

    // ==================== 步骤 6: 切换系统时钟 ====================
    RCC_SYSCLKConfig(RCC_SYSCLKSource_PLLCLK);
    while (RCC_GetSYSCLKSource() != 0x08);  // 0x08 = PLL

    // ==================== 步骤 7: 更新系统时钟变量 ====================
    SystemCoreClockUpdate();

    // ==================== 步骤 8: 使能外设时钟 ====================
    // GPIOA, GPIOB: 在 APB2 上
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);
    
    // AFIO: 重映射功能，需要使能
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_AFIO, ENABLE);
    
    // USART1: 在 APB2 上
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_USART1, ENABLE);
    
    // USART2: 在 APB1 上
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_USART2, ENABLE);
}

/**
 * @brief GPIO 初始化 (LED + USART)
 * 使用 SPL 库的 GPIO_InitTypeDef 结构体
 */
void GPIO_Init(void) {
    GPIO_InitTypeDef GPIO_InitStructure;

    // ==================== LED 初始化 (PB0, PB1, PB5) ====================
    // 配置为推挽输出，50MHz
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_0 | GPIO_Pin_1 | GPIO_Pin_5;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;      // 推挽输出
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;     // 50MHz
    GPIO_Init(GPIOB, &GPIO_InitStructure);

    // 初始化为高电平（LED 灭）
    GPIO_SetBits(GPIOB, GPIO_Pin_0 | GPIO_Pin_1 | GPIO_Pin_5);

    // ==================== USART1 (PA9 TX, PA10 RX) ====================
    // PA9 TX: 复用推挽输出
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_9;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;       // 复用推挽输出
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA, &GPIO_InitStructure);

    // PA10 RX: 浮空输入
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_10;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;  // 浮空输入
    GPIO_Init(GPIOA, &GPIO_InitStructure);

    // ==================== USART2 (PA2 TX, PA3 RX) ====================
    // PA2 TX: 复用推挽输出
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_2;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA, &GPIO_InitStructure);

    // PA3 RX: 浮空输入
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_3;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_Init(GPIOA, &GPIO_InitStructure);
}

/**
 * @brief USART1 初始化 (115200 baud @ 72MHz)
 * 使用 SPL 库的 USART_InitTypeDef 结构体
 */
void USART1_Init(void) {
    USART_InitTypeDef USART_InitStructure;

    // 配置波特率、数据位、停止位、校验位
    USART_InitStructure.USART_BaudRate = 115200;           // 波特率
    USART_InitStructure.USART_WordLength = USART_WordLength_8b;  // 8 位数据位
    USART_InitStructure.USART_StopBits = USART_StopBits_1; // 1 位停止位
    USART_InitStructure.USART_Parity = USART_Parity_No;    // 无校验
    USART_InitStructure.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;  // 收发

    // 应用配置
    USART_Init(USART1, &USART_InitStructure);

    // 使能 USART1
    USART_Cmd(USART1, ENABLE);
}

/**
 * @brief USART2 初始化 (9600 baud @ 36MHz)
 * 注意：USART2 在 APB1 上，时钟是 36MHz
 */
void USART2_Init(void) {
    USART_InitTypeDef USART_InitStructure;

    // 配置波特率、数据位、停止位、校验位
    USART_InitStructure.USART_BaudRate = 9600;
    USART_InitStructure.USART_WordLength = USART_WordLength_8b;
    USART_InitStructure.USART_StopBits = USART_StopBits_1;
    USART_InitStructure.USART_Parity = USART_Parity_No;
    USART_InitStructure.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;

    // 应用配置
    USART_Init(USART2, &USART_InitStructure);

    // 使能 USART2
    USART_Cmd(USART2, ENABLE);
}

/**
 * @brief 发送一个字节 (SPL 库方式)
 */
void USART_SendByte(USART_TypeDef* USARTx, uint8_t data) {
    // 方式1：直接操作数据寄存器
    USART_SendData(USARTx, data);  // SPL 库函数
    while (USART_GetFlagStatus(USARTx, USART_FLAG_TXE) == RESET);  // 等待发送完成
}

/**
 * @brief 发送字符串
 */
void USART_SendString(USART_TypeDef* USARTx, char* str) {
    while (*str) {
        USART_SendByte(USARTx, *str++);
    }
}

/**
 * @brief printf 重定向到 USART1
 */
int _write(int file, char *ptr, int len) {
    for (int i = 0; i < len; i++) {
        USART_SendByte(USART1, (uint8_t)ptr[i]);
    }
    return len;
}

// ============================================================================
// main 函数（保持原样）
// ============================================================================

int main(void) {
    SystemInit();
    Clock_Init();          // 使用 SPL 库版本
    GPIO_Init();           // 使用 SPL 库版本
    USART1_Init();         // 使用 SPL 库版本
    USART2_Init();         // 使用 SPL 库版本

    printf("\r\n============================================\r\n");
    printf("STM32 UART Lab: Dual-Machine Interconnection\r\n");
    printf("Commands:\r\n");
    printf(" [1] Toggle Remote Red LED\r\n");
    printf(" [2] Toggle Remote Green LED\r\n");
    printf(" [3] Toggle Remote Blue LED\r\n");
    printf("============================================\r\n");

    // LED 初始状态：全灭
    GPIO_SetBits(GPIOB, GPIO_Pin_0 | GPIO_Pin_1 | GPIO_Pin_5);

    while (1) {
        // ----- 任务1：透传 (PC -> 主机 -> 从机) -----
        if (USART_GetFlagStatus(USART1, USART_FLAG_RXNE) == SET) {
            uint8_t ch = USART_ReceiveData(USART1);
            printf("PC Sent: %c\r\n", ch);
            USART_SendByte(USART2, ch);
        }

        // ----- 任务2：接收控制 (从机接收 -> 控制LED) -----
        if (USART_GetFlagStatus(USART2, USART_FLAG_RXNE) == SET) {
            uint8_t cmd = USART_ReceiveData(USART2);
            printf("RX from Other Board: [%c] -> ", cmd);

            switch (cmd) {
                case '1':
                    GPIO_SetBits(GPIOB, GPIO_Pin_1 | GPIO_Pin_5);  // 绿蓝灭
                    GPIO_ResetBits(GPIOB, GPIO_Pin_0);              // 红亮
                    printf("Action: Red LED ON\r\n");
                    break;
                case '2':
                    GPIO_SetBits(GPIOB, GPIO_Pin_0 | GPIO_Pin_5);  // 红蓝灭
                    GPIO_ResetBits(GPIOB, GPIO_Pin_1);              // 绿亮
                    printf("Action: Green LED ON\r\n");
                    break;
                case '3':
                    GPIO_SetBits(GPIOB, GPIO_Pin_0 | GPIO_Pin_1);  // 红绿灭
                    GPIO_ResetBits(GPIOB, GPIO_Pin_5);              // 蓝亮
                    printf("Action: Blue LED ON\r\n");
                    break;
                default:
                    GPIO_SetBits(GPIOB, GPIO_Pin_0 | GPIO_Pin_1 | GPIO_Pin_5);  // 全灭
                    printf("Action: All LEDs OFF\r\n");
                    break;
            }
        }
    }

    return 0;
}

// ============================================================================
// 对比表：寄存器 vs SPL 库
// ============================================================================
/*
┌─────────────────────────┬────────────────────────────┬──────────────────────────┐
│      操作               │      寄存器方式             │      SPL 库方式          │
├─────────────────────────┼────────────────────────────┼──────────────────────────┤
│ 使能时钟                │ RCC->APB2ENR \|=           │ RCC_APB2PeriphClockCmd() │
│                         │   RCC_APB2ENR_IOPAEN       │                          │
├─────────────────────────┼────────────────────────────┼──────────────────────────┤
│ GPIO 初始化             │ GPIOA->CRH &= ~(0x0F<<4)   │ GPIO_InitTypeDef         │
│                         │ GPIOA->CRH \|= (0x0B<<4)   │ GPIO_Init()              │
├─────────────────────────┼────────────────────────────┼──────────────────────────┤
│ 发送数据                │ USART1->DR = data          │ USART_SendData()         │
│                         │ while(!TXE)                │ USART_GetFlagStatus()    │
├─────────────────────────┼────────────────────────────┼──────────────────────────┤
│ 接收数据                │ if (SR & RXNE)             │ USART_GetFlagStatus()    │
│                         │   data = DR                │ USART_ReceiveData()      │
├─────────────────────────┼────────────────────────────┼──────────────────────────┤
│ 使能 USART              │ CR1 \|= UE \| TE \| RE     │ USART_Cmd()              │
├─────────────────────────┼────────────────────────────┼──────────────────────────┤
│ 易读性                  │ ⭐⭐ 需要懂硬件            │ ⭐⭐⭐⭐⭐ 一目了然  │
│ 代码长度                │ ⭐⭐⭐⭐⭐ 简洁             │ ⭐⭐⭐ 较长            │
│ 维护难度                │ ⭐ 困难                    │ ⭐⭐⭐⭐⭐ 很容易     │
└─────────────────────────┴────────────────────────────┴──────────────────────────┘
*/