#include "stm32f1xx.h"
#include <stdint.h>
#include <stdio.h>

// ============================================================================
// Lab 4: ADC 采集与串口传输 (SPL 库版本)
// 使用 SPL 库来配置 ADC，而不是直接操作寄存器
// ============================================================================

// RGB LED 引脚 (本板为低电平点亮，高电平熄灭)
#define LED_R_PIN GPIO_Pin_5   // PB5
#define LED_G_PIN GPIO_Pin_0   // PB0
#define LED_B_PIN GPIO_Pin_1   // PB1

// ADC 相关
#define ADC_CHANNEL 11         // PC1 -> ADC1_IN11

// 函数声明
void Clock_Init(void);
void GPIO_Init(void);
void LED_AllOff(void);
void LED_BlinkOnce(uint32_t ms);
void USART1_Init(uint32_t baudrate);
void USART1_SendString(const char *str);
void ADC1_Init(void);
uint16_t ADC1_ReadChannel(uint8_t channel);
void Delay_ms(uint32_t ms);

// ============================================================================
// 时钟初始化 (72MHz with SPL)
// ============================================================================

void Clock_Init(void) {
    // ==================== 步骤 1: 开启 HSE ====================
    RCC_HSEConfig(RCC_HSE_ON);
    if (RCC_WaitForHSEStartUp() == ERROR) {
        while (1);
    }

    // ==================== 步骤 2: 配置 Flash ====================
    FLASH_PrefetchBufferCmd(FLASH_PrefetchBuffer_Enable);
    FLASH_SetLatency(FLASH_Latency_2);

    // ==================== 步骤 3: 配置总线分频 ====================
    RCC_HCLKConfig(RCC_SYSCLK_Div1);        // AHB: ÷1 → 72MHz
    RCC_PCLK2Config(RCC_HCLK_Div1);         // APB2: ÷1 → 72MHz
    RCC_PCLK1Config(RCC_HCLK_Div2);         // APB1: ÷2 → 36MHz

    // ==================== 步骤 4: 配置 ADC 分频 ====================
    // ADC 时钟 = PCLK2 / 6 = 72MHz / 6 = 12MHz
    RCC_ADCCLKConfig(RCC_PCLK2_Div6);

    // ==================== 步骤 5: 配置 PLL ====================
    RCC_PLLConfig(RCC_PLLSource_HSE, RCC_PLLMul_9);  // HSE ×9 = 72MHz

    // ==================== 步骤 6: 开启 PLL ====================
    RCC_PLLCmd(ENABLE);
    while (RCC_GetFlagStatus(RCC_FLAG_PLLRDY) == RESET);

    // ==================== 步骤 7: 切换系统时钟 ====================
    RCC_SYSCLKConfig(RCC_SYSCLKSource_PLLCLK);
    while (RCC_GetSYSCLKSource() != 0x08);

    // ==================== 步骤 8: 更新系统时钟 ====================
    SystemCoreClockUpdate();

    // ==================== 步骤 9: 使能外设时钟 ====================
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);  // USART1
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);  // LED
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOC, ENABLE);  // ADC 输入
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_AFIO, ENABLE);   // 复用功能
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_USART1, ENABLE); // USART1
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_ADC1, ENABLE);   // ADC1
}

// ============================================================================
// GPIO 初始化 (SPL 库版本)
// ============================================================================

void GPIO_Init(void) {
    GPIO_InitTypeDef GPIO_InitStructure;

    // ==================== LED (PB0, PB1, PB5) ====================
    // 推挽输出，2MHz
    GPIO_InitStructure.GPIO_Pin = LED_R_PIN | LED_G_PIN | LED_B_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_2MHz;
    GPIO_Init(GPIOB, &GPIO_InitStructure);

    // ==================== USART1 (PA9 TX, PA10 RX) ====================
    // PA9: 复用推挽输出，50MHz
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_9;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA, &GPIO_InitStructure);

    // PA10: 浮空输入
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_10;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_Init(GPIOA, &GPIO_InitStructure);

    // ==================== ADC1 (PC1 / CH11) ====================
    // 模拟输入（不配置任何输出方式，让 ADC 直接采样）
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_1;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AIN;  // 模拟输入
    GPIO_Init(GPIOC, &GPIO_InitStructure);
}

// ============================================================================
// LED 控制函数
// ============================================================================

void LED_AllOff(void) {
    GPIO_SetBits(GPIOB, LED_R_PIN | LED_G_PIN | LED_B_PIN);  // 高电平：灭
}

void LED_BlinkOnce(uint32_t ms) {
    GPIO_ResetBits(GPIOB, LED_R_PIN);  // 低电平：亮
    Delay_ms(ms);
    GPIO_SetBits(GPIOB, LED_R_PIN);    // 灭
}

// ============================================================================
// USART1 初始化 (SPL 库版本)
// ============================================================================

void USART1_Init(uint32_t baudrate) {
    USART_InitTypeDef USART_InitStructure;

    // 配置 USART1
    USART_InitStructure.USART_BaudRate = baudrate;
    USART_InitStructure.USART_WordLength = USART_WordLength_8b;
    USART_InitStructure.USART_StopBits = USART_StopBits_1;
    USART_InitStructure.USART_Parity = USART_Parity_No;
    USART_InitStructure.USART_Mode = USART_Mode_Tx;  // 只需发送

    USART_Init(USART1, &USART_InitStructure);
    USART_Cmd(USART1, ENABLE);
}

void USART1_SendString(const char *str) {
    while (*str) {
        while (USART_GetFlagStatus(USART1, USART_FLAG_TXE) == RESET);
        USART_SendData(USART1, (uint8_t)(*str++));
    }
}

// ============================================================================
// ADC1 初始化 (SPL 库版本) ← 这里是重点！
// ============================================================================

void ADC1_Init(void) {
    ADC_InitTypeDef ADC_InitStructure;

    // ==================== 配置 ADC ====================
    // 规则通道序列长度：1 次转换
    ADC_InitStructure.ADC_Mode = ADC_Mode_Independent;              // 独立模式
    ADC_InitStructure.ADC_ScanConvMode = DISABLE;                  // 非扫描模式
    ADC_InitStructure.ADC_ContinuousConvMode = DISABLE;            // 单次转换
    ADC_InitStructure.ADC_ExternalTrigConv = ADC_ExternalTrigConv_None;  // 软件触发
    ADC_InitStructure.ADC_DataAlign = ADC_DataAlign_Right;         // 右对齐
    ADC_InitStructure.ADC_NbrOfChannel = 1;                        // 1 个通道

    ADC_Init(ADC1, &ADC_InitStructure);

    // ==================== ADC 电源上电 ====================
    ADC_Cmd(ADC1, ENABLE);

    // 等待稳定（延迟 1ms）
    Delay_ms(1);

    // ==================== ADC 复位校准 ====================
    ADC_ResetCalibration(ADC1);
    while (ADC_GetResetCalibrationStatus(ADC1));

    // ==================== ADC 校准 ====================
    ADC_StartCalibration(ADC1);
    while (ADC_GetCalibrationStatus(ADC1));
}

// ============================================================================
// ADC 读取函数 (SPL 库版本) ← 这里是重点！
// ============================================================================

uint16_t ADC1_ReadChannel(uint8_t channel) {
    ADC_RegularChannelConfig(
        ADC1,                          // ADC 模块
        channel,                       // 通道号 (11 = PC1)
        1,                             // 规则序列位置 (1 = 第一个)
        ADC_SampleTime_239Cycles5      // 采样时间 (239.5 周期，用于高阻输入)
    );
    //                    ↑ 这个采样时间可以选择：
    //                      ADC_SampleTime_1Cycles5
    //                      ADC_SampleTime_7Cycles5
    //                      ADC_SampleTime_13Cycles5
    //                      ADC_SampleTime_28Cycles5
    //                      ADC_SampleTime_41Cycles5
    //                      ADC_SampleTime_55Cycles5
    //                      ADC_SampleTime_71Cycles5
    //                      ADC_SampleTime_239Cycles5 (最稳定)

    // 启动软件转换
    ADC_SoftwareStartConvCmd(ADC1, ENABLE);

    // 等待转换完成
    while (ADC_GetFlagStatus(ADC1, ADC_FLAG_EOC) == RESET);

    // 读取转换结果
    return ADC_GetConversionValue(ADC1);
}

// ============================================================================
// 延时函数 (SysTick)
// ============================================================================

void Delay_ms(uint32_t ms) {
    SysTick_Config(SystemCoreClock / 1000);  // 1ms 中断
    
    for (uint32_t i = 0; i < ms; i++) {
        while ((SysTick->CTRL & SysTick_CTRL_COUNTFLAG_Msk) == 0);
    }
    
    SysTick->CTRL = 0;  // 关闭 SysTick
}

// ============================================================================
// main 函数
// ============================================================================

int main(void) {
    SystemInit();
    Clock_Init();
    GPIO_Init();
    LED_AllOff();
    LED_BlinkOnce(100);

    USART1_Init(115200);
    ADC1_Init();

    USART1_SendString("\r\n=== Lab4: ADC(PC1/CH11) -> USART1 (SPL Version) ===\r\n");

    char buf[64];
    while (1) {
        // 读取 ADC 值（通道 11 = PC1）
        uint16_t raw = ADC1_ReadChannel(11);
        
        // 转换为毫伏 (3.3V = 3300mV, 12bit = 4095)
        uint32_t mv = (uint32_t)raw * 3300U / 4095U;

        // 格式化并发送
        snprintf(buf, sizeof(buf), "ADC=%u, %lumV\r\n", (unsigned)raw, (unsigned long)mv);
        USART1_SendString(buf);

        Delay_ms(200);
    }

    return 0;
}