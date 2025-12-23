/**
 * ============================================================================
 * Lab 2-3 SPL 库示例: 使用 4 个独立 LED (PB0-PB3)
 * ============================================================================
 * 功能说明：
 * 1. SysTick 控制 LED0 (PB0), 间隔 2s 闪烁
 * 2. TIM6 控制 LED1 (PB1), 间隔 1s 闪烁
 * 3. LED2 (PB2) 和 LED3 (PB3) 手动控制
 * 4. PA0 按键控制定时器启停
 * 
 * 注意：低电平亮，高电平灭
 * ============================================================================
 */

#include "stm32f1xx.h"
#include <stdint.h>

// ============================================================================
// LED 引脚定义 (PB0-PB3)
// ============================================================================
#define LED0_PIN    GPIO_Pin_0     // PB0
#define LED1_PIN    GPIO_Pin_1     // PB1
#define LED2_PIN    GPIO_Pin_2     // PB2
#define LED3_PIN    GPIO_Pin_3     // PB3

// 按键定义 (PA0)
#define KEY_PIN     GPIO_Pin_0     // PA0

// ============================================================================
// 全局变量
// ============================================================================
volatile uint8_t led0_on = 0;           // LED0 状态
volatile uint8_t led1_on = 0;           // LED1 状态
volatile uint8_t timer_running = 0;     // 定时器运行状态

// ============================================================================
// 软件延时函数
// ============================================================================
void delay_ms_soft(uint32_t ms) {
    for (uint32_t i = 0; i < ms * 7200; i++) {
        __NOP();
    }
}

// ============================================================================
// 中断服务函数
// ============================================================================

/**
 * @brief SysTick 中断处理函数
 * 功能: 每 2 秒翻转 LED0 状态
 */
void SysTick_Handler(void) {
    static uint32_t tick_cnt = 0;
    tick_cnt++;
    
    if (tick_cnt >= 2000) {     // 2000 × 1ms = 2s
        tick_cnt = 0;
        led0_on = !led0_on;
        
        // 更新 LED0
        if (led0_on) {
            GPIO_ResetBits(GPIOB, LED0_PIN);    // 点亮
        } else {
            GPIO_SetBits(GPIOB, LED0_PIN);      // 熄灭
        }
    }
}

/**
 * @brief TIM6 中断处理函数
 * 功能: 每 1 秒翻转 LED1 状态
 */
void TIM6_DAC_IRQHandler(void) {
    if (TIM_GetITStatus(TIM6, TIM_IT_Update) != RESET) {
        TIM_ClearITPendingBit(TIM6, TIM_IT_Update);
        
        led1_on = !led1_on;
        
        // 更新 LED1
        if (led1_on) {
            GPIO_ResetBits(GPIOB, LED1_PIN);    // 点亮
        } else {
            GPIO_SetBits(GPIOB, LED1_PIN);      // 熄灭
        }
    }
}

// ============================================================================
// 初始化函数
// ============================================================================

/**
 * @brief 系统时钟配置
 * 配置: 8MHz HSE × 9 = 72MHz
 *       AHB: 72MHz, APB2: 72MHz, APB1: 36MHz
 */
void SystemClock_Config(void) {
    // 步骤 1: 开启 HSE
    RCC_HSEConfig(RCC_HSE_ON);
    if (RCC_WaitForHSEStartUp() == ERROR) {
        while (1);  // HSE 启动失败
    }

    // 步骤 2: 配置 Flash
    FLASH_PrefetchBufferCmd(FLASH_PrefetchBuffer_Enable);
    FLASH_SetLatency(FLASH_Latency_2);

    // 步骤 3: 配置总线分频
    RCC_HCLKConfig(RCC_SYSCLK_Div1);        // AHB: ÷1 → 72MHz
    RCC_PCLK2Config(RCC_HCLK_Div1);         // APB2: ÷1 → 72MHz
    RCC_PCLK1Config(RCC_HCLK_Div2);         // APB1: ÷2 → 36MHz

    // 步骤 4: 配置 PLL
    // PLL 时钟源 = HSE (8MHz)，倍频系数 = 9
    RCC_PLLConfig(RCC_PLLSource_HSE, RCC_PLLMul_9);

    // 步骤 5: 开启 PLL
    RCC_PLLCmd(ENABLE);
    while (RCC_GetFlagStatus(RCC_FLAG_PLLRDY) == RESET);

    // 步骤 6: 切换系统时钟源到 PLL
    RCC_SYSCLKConfig(RCC_SYSCLKSource_PLLCLK);
    while (RCC_GetSYSCLKSource() != 0x08);  // 等待切换完成

    // 步骤 7: 更新系统时钟变量
    SystemCoreClockUpdate();
}

/**
 * @brief GPIO 初始化函数
 * 配置:
 *   PA0: 上拉输入 (按键)
 *   PB0-PB3: 推挽输出 (LED)
 */
void GPIO_Init_All(void) {
    GPIO_InitTypeDef GPIO_InitStructure;

    // ====== GPIOA 配置 ======
    // 使能 GPIOA 时钟
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);

    // PA0: 上拉输入 (按键)
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_0;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;       // 上拉输入
    GPIO_Init(GPIOA, &GPIO_InitStructure);

    // ====== GPIOB 配置 ======
    // 使能 GPIOB 时钟
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);

    // PB0-PB3: 推挽输出 (LED)
    GPIO_InitStructure.GPIO_Pin = LED0_PIN | LED1_PIN | LED2_PIN | LED3_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;    // 推挽输出
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_2MHz;    // 2MHz
    GPIO_Init(GPIOB, &GPIO_InitStructure);

    // 初始状态: 所有 LED 熄灭 (输出高电平)
    GPIO_SetBits(GPIOB, LED0_PIN | LED1_PIN | LED2_PIN | LED3_PIN);
}

/**
 * @brief 定时器初始化函数
 * 配置:
 *   SysTick: 1ms 中断一次 (2s 翻转 LED0)
 *   TIM6: 1s 中断一次 (翻转 LED1)
 */
void Timer_Init(void) {
    TIM_TimeBaseInitTypeDef TIM_TimeBaseStructure;
    NVIC_InitTypeDef NVIC_InitStructure;

    // ====== SysTick 配置 ======
    // 配置为 1ms 中断一次
    SysTick_Config(SystemCoreClock / 1000);
    SysTick->CTRL &= ~SysTick_CTRL_ENABLE_Msk;  // 先关闭

    // ====== TIM6 配置 ======
    // 使能 TIM6 时钟
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM6, ENABLE);

    // 配置 TIM6 时基
    TIM_TimeBaseStructure.TIM_Period = 9999;                       // ARR: 10000 计数
    TIM_TimeBaseStructure.TIM_Prescaler = 7199;                    // PSC: 分频 7200
    TIM_TimeBaseStructure.TIM_ClockDivision = TIM_CKD_DIV1;        // 时钟分频 ÷1
    TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up;    // 向上计数
    TIM_TimeBaseInit(TIM6, &TIM_TimeBaseStructure);
    
    // 计算: 72MHz / 7200 = 10kHz, 10000 × 0.1ms = 1s

    // 使能 TIM6 更新中断
    TIM_ITConfig(TIM6, TIM_IT_Update, ENABLE);

    // 配置 NVIC
    NVIC_InitStructure.NVIC_IRQChannel = TIM6_DAC_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 0;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0;
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStructure);

    // 先关闭 TIM6 (由按键启动)
    TIM_Cmd(TIM6, DISABLE);
}

/**
 * @brief 按键处理函数
 * 功能: 检测 PA0 按键，启停定时器
 */
void Key_Handle(void) {
    // 判断按键是否按下 (低电平)
    if (GPIO_ReadInputDataBit(GPIOA, KEY_PIN) == 0) {
        delay_ms_soft(20);  // 消抖
        
        if (GPIO_ReadInputDataBit(GPIOA, KEY_PIN) == 0) {
            // 确认按键按下，翻转定时器状态
            timer_running = !timer_running;

            if (timer_running) {
                // 启动定时器
                SysTick->CTRL |= SysTick_CTRL_ENABLE_Msk;
                TIM_Cmd(TIM6, ENABLE);
            } else {
                // 停止定时器，同时熄灭 LED0 和 LED1
                SysTick->CTRL &= ~SysTick_CTRL_ENABLE_Msk;
                TIM_Cmd(TIM6, DISABLE);
                GPIO_SetBits(GPIOB, LED0_PIN | LED1_PIN);
                led0_on = 0;
                led1_on = 0;
            }

            // 等待按键释放
            while (GPIO_ReadInputDataBit(GPIOA, KEY_PIN) == 0);
            delay_ms_soft(20);  // 释放消抖
        }
    }
}

// ============================================================================
// 主函数
// ============================================================================

int main(void) {
    // 初始化
    SystemInit();
    SystemClock_Config();
    GPIO_Init_All();
    Timer_Init();

    // 主循环
    while (1) {
        // 处理按键
        Key_Handle();

        // 手动控制 LED2 和 LED3 (示例)
        // 可在此处添加其他逻辑
        // 例如: 根据外部输入切换 LED2 和 LED3
    }
}

// ============================================================================
// 说明
// ============================================================================
/*
 * SPL 库的优点：
 * 
 * 1. GPIO 初始化更清晰
 *    - 使用结构体 GPIO_InitTypeDef，所有参数一目了然
 *    - 代码易维护和修改
 * 
 * 2. 时钟配置更规范
 *    - RCC_APB2PeriphClockCmd() 代替 RCC->APB2ENR |=
 *    - RCC_HSEConfig() 代替直接操作 RCC->CR
 *    - 函数名清晰表达意图
 * 
 * 3. 定时器配置更标准
 *    - TIM_TimeBaseInitTypeDef 结构体管理所有参数
 *    - TIM_TimeBaseInit() 一次性配置完成
 *    - TIM_ITConfig()、TIM_Cmd() 等函数易用
 * 
 * 4. 中断处理更规范
 *    - NVIC_InitTypeDef 结构体配置中断优先级
 *    - TIM_GetITStatus()、TIM_ClearITPendingBit() 处理中断标志
 * 
 * 5. GPIO 读写更直观
 *    - GPIO_ReadInputDataBit() 读取单个引脚
 *    - GPIO_SetBits()、GPIO_ResetBits() 控制输出
 *    - 代码意图清晰
 * 
 * 与寄存器直接操作的对比：
 * 
 * 寄存器方式 (原 lab2_3.c):
 *   - 代码行数少
 *   - 需要理解硬件细节
 *   - 易出错
 *   - 难维护
 * 
 * SPL 库方式 (本文件):
 *   - 代码行数多
 *   - 不需要记住寄存器位定义
 *   - 难度低
 *   - 易维护和扩展
 * 
 * 选择建议：
 * - 学习阶段：推荐 SPL 库方式（本示例）
 * - 生产项目：两种方式都可以，看团队风格
 * - 性能要求严格：可用寄存器直接操作
 */
