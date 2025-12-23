# 📘 STM32F103 SPL 库开发完整笔记

> **适用芯片**：STM32F103 系列  
> **开发库**：标准外设库（SPL - Standard Peripheral Library）  
> **系统时钟**：72MHz（外部晶振 8MHz × PLL 9 倍频）

---

## 📚 目录

1. [⏰ 时钟系统（RCC）](#-时钟系统rcc)
2. [📌 GPIO 控制](#-gpio-控制)
3. [⏲️ 定时器系统](#️-定时器系统)
4. [📡 USART 串口通信](#-usart-串口通信)
5. [📊 ADC 模数转换](#-adc-模数转换)
6. [🔧 常用工具函数](#-常用工具函数)
7. [📋 SPL 与寄存器对照表](#-spl-与寄存器对照表)
8. [🎯 典型 main 函数模板](#-典型-main-函数模板)

---

## ⏰ 时钟系统（RCC）

### 1.1 时钟树结构图

```
外部晶振 (HSE 8MHz)
    │
    ├─── PLL (×9) = 72MHz
    │      │
    │      └─── SYSCLK (72MHz)
    │             │
    │             ├─── AHB (÷1) = 72MHz ──→ CPU、Flash、DMA、SRAM
    │             │
    │             ├─── APB2 (÷1) = 72MHz ──→ GPIOA~E、USART1、ADC1、TIM1、AFIO
    │             │                          【定时器时钟 APB2 × 1 = 72MHz】
    │             │
    │             └─── APB1 (÷2) = 36MHz ──→ USART2/3、TIM2~7、I2C、SPI2/3
    │                                        【定时器时钟 APB1 × 2 = 72MHz】
    │
    └─── ADC 分频 (÷6) = 12MHz ──→ ADC1/ADC2（推荐范围：1~14MHz）
```

**关键规则**：
- APB1 最大 36MHz，超频会导致外设失效
- APB2 最大 72MHz
- **定时器时钟特殊规则**：
  - APB1 定时器（TIM2~7）：如果 APB1 预分频系数 = 1，则时钟 = APB1；否则 = APB1 × 2
  - APB2 定时器（TIM1）：如果 APB2 预分频系数 = 1，则时钟 = APB2；否则 = APB2 × 2

---

### 1.2 系统时钟配置（72MHz）

```c
void SystemClock_Config(void) {
    // ==================== 步骤 1：开启外部高速时钟 HSE (8MHz) ====================
    RCC_HSEConfig(RCC_HSE_ON);
    if (RCC_WaitForHSEStartUp() == ERROR) {
        while (1);  // HSE 启动失败，进入死循环（实际应用中应切换到 HSI）
    }

    // ==================== 步骤 2：配置 Flash 等待周期（必须！） ====================
    // 原因：当系统时钟 > 48MHz 时，Flash 读取需要额外等待周期
    FLASH_PrefetchBufferCmd(FLASH_PrefetchBuffer_Enable);  // 使能预取缓冲（提高性能）
    FLASH_SetLatency(FLASH_Latency_2);  // 2 个等待周期（48~72MHz 必须）

    // ==================== 步骤 3：配置总线分频 ====================
    RCC_HCLKConfig(RCC_SYSCLK_Div1);     // AHB:  SYSCLK ÷ 1 = 72MHz
    RCC_PCLK2Config(RCC_HCLK_Div1);      // APB2: AHB ÷ 1 = 72MHz
    RCC_PCLK1Config(RCC_HCLK_Div2);      // APB1: AHB ÷ 2 = 36MHz（最大 36MHz）

    // ==================== 步骤 4：配置 ADC 时钟分频（可选） ====================
    RCC_ADCCLKConfig(RCC_PCLK2_Div6);    // ADC = 72MHz / 6 = 12MHz（推荐 12~14MHz）

    // ==================== 步骤 5：配置 PLL ====================
    RCC_PLLConfig(RCC_PLLSource_HSE, RCC_PLLMul_9);  // HSE × 9 = 8MHz × 9 = 72MHz

    // ==================== 步骤 6：开启 PLL ====================
    RCC_PLLCmd(ENABLE);
    while (RCC_GetFlagStatus(RCC_FLAG_PLLRDY) == RESET);  // 等待 PLL 锁定

    // ==================== 步骤 7：切换系统时钟到 PLL ====================
    RCC_SYSCLKConfig(RCC_SYSCLKSource_PLLCLK);
    while (RCC_GetSYSCLKSource() != 0x08);  // 等待切换完成（0x08 = PLL）

    // ==================== 步骤 8：更新系统时钟变量（必须！） ====================
    SystemCoreClockUpdate();  // 更新全局变量 SystemCoreClock = 72000000
                              // 不调用会导致延时函数、外设时钟计算错误！

    // ==================== 步骤 9：使能外设时钟（按需启用） ====================
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);   // GPIO A
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);   // GPIO B
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOC, ENABLE);   // GPIO C
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_AFIO, ENABLE);    // 复用功能（USART/SPI/I2C 必须）
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_USART1, ENABLE);  // USART1
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_ADC1, ENABLE);    // ADC1
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_USART2, ENABLE);  // USART2
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM6, ENABLE);    // TIM6
}
```

---

### 1.3 外设时钟使能速查表

| 外设类型 | 总线 | SPL 库函数 | 时钟频率 |
|---------|------|-----------|---------|
| **GPIO** |
| GPIOA/B/C/D/E | APB2 | `RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOx, ENABLE)` | 72MHz |
| **USART** |
| USART1 | APB2 | `RCC_APB2PeriphClockCmd(RCC_APB2Periph_USART1, ENABLE)` | 72MHz |
| USART2/3 | APB1 | `RCC_APB1PeriphClockCmd(RCC_APB1Periph_USARTx, ENABLE)` | 36MHz |
| **定时器** |
| TIM1 | APB2 | `RCC_APB2PeriphClockCmd(RCC_APB2Periph_TIM1, ENABLE)` | 72MHz |
| TIM2~7 | APB1 | `RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIMx, ENABLE)` | **72MHz**（分频×2）|
| **ADC** |
| ADC1/2 | APB2 | `RCC_APB2PeriphClockCmd(RCC_APB2Periph_ADCx, ENABLE)` | 12MHz（分频）|
| **其他** |
| AFIO（复用） | APB2 | `RCC_APB2PeriphClockCmd(RCC_APB2Periph_AFIO, ENABLE)` | 72MHz |
| I2C1/2 | APB1 | `RCC_APB1PeriphClockCmd(RCC_APB1Periph_I2Cx, ENABLE)` | 36MHz |
| SPI1 | APB2 | `RCC_APB2PeriphClockCmd(RCC_APB2Periph_SPI1, ENABLE)` | 72MHz |
| SPI2 | APB1 | `RCC_APB1PeriphClockCmd(RCC_APB1Periph_SPI2, ENABLE)` | 36MHz |

---

### 1.4 常见易错点

| 问题 | 原因 | 解决方法 |
|-----|------|---------|
| 系统不稳定、死机 | 未配置 Flash 等待周期 | **必须调用** `FLASH_SetLatency(FLASH_Latency_2)` |
| APB1 外设不工作 | APB1 超频（>36MHz） | 确保 APB1 ≤ 36MHz（使用 `RCC_HCLK_Div2`）|
| ADC 精度低、噪声大 | ADC 时钟超频（>14MHz） | 使用 `RCC_PCLK2_Div6`（12MHz）或 `Div8`（9MHz）|
| 延时不准确 | 未调用 `SystemCoreClockUpdate()` | 系统时钟配置后**必须调用** |
| USART/SPI 不工作 | 未使能 AFIO 时钟 | 使能 `RCC_APB2Periph_AFIO` |
| 外设无响应 | 未使能外设时钟 | 使用外设前**必须先使能其时钟** |

---

## 📌 GPIO 控制

### 2.1 GPIO 模式详解

#### 输入模式（4 种）

| 模式 | SPL 宏定义 | 电气特性 | 典型应用 |
|-----|-----------|---------|---------|
| **模拟输入** | `GPIO_Mode_AIN` | 高阻态，模拟信号直通 ADC | ADC 采样、温度传感器 |
| **浮空输入** | `GPIO_Mode_IN_FLOATING` | 高阻态，电平由外部决定 | 外部电路提供明确电平的信号 |
| **上拉输入** ⭐ | `GPIO_Mode_IPU` | 内部接上拉电阻（默认高电平） | **按键**（按下拉低）、检测低电平信号 |
| **下拉输入** | `GPIO_Mode_IPD` | 内部接下拉电阻（默认低电平） | 按键（按下拉高）、检测高电平信号 |

#### 输出模式（4 种）

| 模式 | SPL 宏定义 | 电气特性 | 典型应用 |
|-----|-----------|---------|---------|
| **推挽输出** ⭐ | `GPIO_Mode_Out_PP` | 能主动驱动高低电平，驱动能力强 | **LED**、继电器、普通 GPIO 输出 |
| **开漏输出** | `GPIO_Mode_Out_OD` | 只能主动输出低电平，高电平需外部上拉 | I2C 总线（多主机）、LED（需上拉）|
| **复用推挽** ⭐ | `GPIO_Mode_AF_PP` | 推挽输出，控制权交给外设 | **USART TX**、SPI CLK/MOSI |
| **复用开漏** | `GPIO_Mode_AF_OD` | 开漏输出，控制权交给外设 | I2C SDA/SCL（外设模式）|

---

### 2.2 GPIO 初始化示例

```c
void GPIO_Init_All(void) {
    GPIO_InitTypeDef GPIO_InitStructure;

    // ==================== LED（PB0/PB1/PB5）- 推挽输出 ====================
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_0 | GPIO_Pin_1 | GPIO_Pin_5;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;      // 推挽输出
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_2MHz;      // 速度 2MHz（LED 低速即可）
    GPIO_Init(GPIOB, &GPIO_InitStructure);
    GPIO_SetBits(GPIOB, GPIO_Pin_0 | GPIO_Pin_1 | GPIO_Pin_5);  // 初始高电平（灭）

    // ==================== 按键（PA0）- 上拉输入 ====================
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_0;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;         // 上拉输入（默认高电平，按下拉低）
    GPIO_Init(GPIOA, &GPIO_InitStructure);

    // ==================== USART1 TX（PA9）- 复用推挽输出 ====================
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_9;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;       // 复用推挽输出
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;     // 高速（串口推荐 50MHz）
    GPIO_Init(GPIOA, &GPIO_InitStructure);

    // ==================== USART1 RX（PA10）- 浮空输入 ====================
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_10;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING; // 浮空输入
    GPIO_Init(GPIOA, &GPIO_InitStructure);

    // ==================== ADC 输入（PC1）- 模拟输入 ====================
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_1;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AIN;         // 模拟输入
    GPIO_Init(GPIOC, &GPIO_InitStructure);
}
```

---

### 2.3 GPIO 读写操作

#### 输出操作

```c
// ========== 单引脚操作 ==========
GPIO_SetBits(GPIOB, GPIO_Pin_0);                // 置 1（高电平）
GPIO_ResetBits(GPIOB, GPIO_Pin_0);              // 清 0（低电平）
GPIO_WriteBit(GPIOB, GPIO_Pin_0, Bit_SET);      // 写入指定电平（Bit_SET 或 Bit_RESET）

// ========== 多引脚同时操作 ==========
GPIO_SetBits(GPIOB, GPIO_Pin_0 | GPIO_Pin_1);   // 同时置 1
GPIO_ResetBits(GPIOB, GPIO_Pin_0 | GPIO_Pin_1); // 同时清 0

// ========== 写入整个端口 ==========
GPIO_Write(GPIOB, 0xFFFF);  // 写入 16 位数据（0x0001 = 只有 Pin0 为高）
```

#### 输入操作

```c
// ========== 单引脚读取 ==========
if (GPIO_ReadInputDataBit(GPIOA, GPIO_Pin_0) == 0) {
    // 按键按下（低电平）
}

// ========== 读取整个端口 ==========
uint16_t port_value = GPIO_ReadInputData(GPIOA);  // 读取 16 位数据
```

#### 常用宏定义

```c
// LED 控制宏（共阴极：低电平亮，高电平灭）
#define LED_ON(port, pin)   GPIO_ResetBits((port), (pin))   // 低电平 → 亮
#define LED_OFF(port, pin)  GPIO_SetBits((port), (pin))     // 高电平 → 灭
#define LED_TOGGLE(port, pin) ((GPIO_ReadOutputDataBit((port), (pin)) == Bit_SET) ? \
                               GPIO_ResetBits((port), (pin)) : GPIO_SetBits((port), (pin)))

// 按键读取宏（上拉输入：未按下 = 1，按下 = 0）
#define KEY_PRESSED(port, pin)  (GPIO_ReadInputDataBit((port), (pin)) == 0)
```

---

### 2.4 GPIO 引脚定义速查

SPL 库预定义的引脚常量（位于 `stm32f1xx_gpio.h`）：

```c
#define GPIO_Pin_0    ((uint16_t)0x0001)  // 1 << 0
#define GPIO_Pin_1    ((uint16_t)0x0002)  // 1 << 1
#define GPIO_Pin_2    ((uint16_t)0x0004)  // 1 << 2
#define GPIO_Pin_3    ((uint16_t)0x0008)  // 1 << 3
#define GPIO_Pin_4    ((uint16_t)0x0010)  // 1 << 4
#define GPIO_Pin_5    ((uint16_t)0x0020)  // 1 << 5
#define GPIO_Pin_6    ((uint16_t)0x0040)  // 1 << 6
#define GPIO_Pin_7    ((uint16_t)0x0080)  // 1 << 7
#define GPIO_Pin_8    ((uint16_t)0x0100)  // 1 << 8
#define GPIO_Pin_9    ((uint16_t)0x0200)  // 1 << 9
#define GPIO_Pin_10   ((uint16_t)0x0400)  // 1 << 10
#define GPIO_Pin_11   ((uint16_t)0x0800)  // 1 << 11
#define GPIO_Pin_12   ((uint16_t)0x1000)  // 1 << 12
#define GPIO_Pin_13   ((uint16_t)0x2000)  // 1 << 13
#define GPIO_Pin_14   ((uint16_t)0x4000)  // 1 << 14
#define GPIO_Pin_15   ((uint16_t)0x8000)  // 1 << 15
#define GPIO_Pin_All  ((uint16_t)0xFFFF)  // 所有引脚
```

---

## ⏲️ 定时器系统

### 3.1 定时器分类

| 类型 | 定时器 | 总线 | 时钟频率 | 位数 | 主要功能 |
|-----|-------|------|---------|-----|---------|
| **系统定时器** | SysTick | Cortex-M3 内核 | 72MHz | 24位 | 系统时基、简单延时 |
| **基础定时器** | TIM6/7 | APB1 | 72MHz（×2） | 16位 | 定时中断、DAC 触发 |
| **通用定时器** ⭐ | TIM2/3/4/5 | APB1 | 72MHz（×2） | 16位 | **PWM、输入捕获、编码器** |
| **高级定时器** | TIM1/8 | APB2 | 72MHz | 16位 | 互补 PWM、死区、电机控制 |

**功能对比表**：

```
┌───────────┬────────┬───────┬──────┬────────┬──────────┐
│   类型    │ 中断   │ PWM   │ 捕获 │ 编码器 │  死区    │
├───────────┼────────┼───────┼──────┼────────┼──────────┤
│ SysTick   │   ✓    │   ✗   │  ✗   │   ✗    │    ✗     │
│ TIM6/7    │   ✓    │   ✗   │  ✗   │   ✗    │    ✗     │
│ TIM2~5    │   ✓    │   ✓   │  ✓   │   ✓    │    ✗     │
│ TIM1/8    │   ✓    │   ✓   │  ✓   │   ✓    │    ✓     │
└───────────┴────────┴───────┴──────┴────────┴──────────┘
```

---

### 3.2 TIM6 基础定时器（定时中断）

#### 初始化示例

```c
void TIM6_Init(uint16_t period_ms) {
    TIM_TimeBaseInitTypeDef TIM_TimeBaseStructure;
    NVIC_InitTypeDef NVIC_InitStructure;

    // 使能 TIM6 时钟
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM6, ENABLE);

    // ==================== 配置时基单元 ====================
    // 计算公式：中断周期 = (Period + 1) × (Prescaler + 1) / 时钟频率
    //         = (9999 + 1) × (7199 + 1) / 72MHz
    //         = 10000 × 7200 / 72000000
    //         = 1 秒

    TIM_TimeBaseStructure.TIM_Period = 10000 * period_ms - 1;  // ARR：自动重装值
    TIM_TimeBaseStructure.TIM_Prescaler = 7199;                 // PSC：分频系数（72MHz / 7200 = 10kHz）
    TIM_TimeBaseStructure.TIM_ClockDivision = TIM_CKD_DIV1;     // 时钟分割（用于输入滤波）
    TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up; // 向上计数
    TIM_TimeBaseInit(TIM6, &TIM_TimeBaseStructure);

    // ==================== 使能更新中断 ====================
    TIM_ITConfig(TIM6, TIM_IT_Update, ENABLE);

    // ==================== 配置 NVIC ====================
    NVIC_InitStructure.NVIC_IRQChannel = TIM6_DAC_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 0;  // 抢占优先级
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0;         // 子优先级
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStructure);

    // ==================== 启动定时器 ====================
    TIM_Cmd(TIM6, ENABLE);  // 或 DISABLE（按需启停）
}
```

#### 中断处理函数

```c
void TIM6_DAC_IRQHandler(void) {
    if (TIM_GetITStatus(TIM6, TIM_IT_Update) != RESET) {
        TIM_ClearITPendingBit(TIM6, TIM_IT_Update);  // ⚠️ 必须清除标志位！
        
        // 用户代码：LED 翻转
        static uint8_t led_state = 0;
        led_state = !led_state;
        GPIO_WriteBit(GPIOB, GPIO_Pin_0, led_state);
    }
}
```

#### 时基参数详解

| 参数 | 寄存器 | 取值范围 | 说明 |
|-----|-------|---------|-----|
| `TIM_Period` | ARR | 0 ~ 65535 | 计数目标值（计数到此值产生中断） |
| `TIM_Prescaler` | PSC | 0 ~ 65535 | 分频系数（实际分频 = PSC + 1） |
| `TIM_ClockDivision` | CKD | DIV1/2/4 | 用于输入滤波和死区（一般用 DIV1） |
| `TIM_CounterMode` | CR1.DIR | Up/Down/Center | 向上/向下/中心对齐计数 |

**时钟计算公式**：

```
定时器输入时钟 = APB1 × 2 = 36MHz × 2 = 72MHz（因为 APB1 预分频系数 ≠ 1）
分频后时钟 = 72MHz / (Prescaler + 1) = 72MHz / 7200 = 10kHz
中断周期 = (Period + 1) / 分频后时钟 = 10000 / 10kHz = 1 秒
```

---

### 3.3 SysTick 系统定时器（延时）

#### 精确延时函数

```c
void Delay_ms(uint32_t ms) {
    // 配置 SysTick 为 1ms 中断
    SysTick_Config(SystemCoreClock / 1000);  // 72MHz / 1000 = 72000（1ms 计数值）
    
    for (uint32_t i = 0; i < ms; i++) {
        // 等待 COUNTFLAG 标志位（计数从 LOAD 减到 0 时置位）
        while ((SysTick->CTRL & SysTick_CTRL_COUNTFLAG_Msk) == 0);
    }
    
    SysTick->CTRL = 0;  // 关闭 SysTick
}
```

#### SysTick 与 TIMx 的选择

| 场景 | 推荐定时器 | 原因 |
|-----|-----------|-----|
| 系统时基（如 RTOS） | SysTick | 内核定时器，不占用外设资源 |
| 简单延时（ms 级） | SysTick | 简单易用，无需配置外设时钟 |
| 精确定时中断 | TIM6/7 | 16 位计数，配置灵活 |
| PWM 输出 | TIM2~5 | 通用定时器支持 4 通道 PWM |
| 输入捕获/编码器 | TIM2~5 | 通用定时器支持捕获功能 |
| 电机控制 | TIM1/8 | 高级定时器支持互补 PWM 和死区 |

---

## 📡 USART 串口通信

### 4.1 USART1 和 USART2 的区别

| 特性 | USART1 | USART2 |
|------|--------|--------|
| **所在总线** | APB2（72MHz） | APB1（36MHz） |
| **最大波特率** | 4.5Mbps | 2.25Mbps |
| **推荐波特率** | 115200 | 9600 |
| **引脚** | PA9（TX）、PA10（RX） | PA2（TX）、PA3（RX） |
| **典型应用** | **PC 调试**、高速通信 | 板间通信、低速外设 |
| **时钟使能** | `RCC_APB2Periph_USART1` | `RCC_APB1Periph_USART2` |

**为什么 USART1 常用于 PC 调试？**
- USB 转串口（如 CH340）通常连接到 USART1
- 高速（115200 baud）适合大量调试输出
- APB2 总线频率高，波特率误差小

---

### 4.2 USART 初始化

```c
void USART1_Init(uint32_t baudrate) {
    USART_InitTypeDef USART_InitStructure;

    // ==================== 配置 USART 参数 ====================
    USART_InitStructure.USART_BaudRate = baudrate;              // 波特率（如 115200）
    USART_InitStructure.USART_WordLength = USART_WordLength_8b; // 8 位数据位
    USART_InitStructure.USART_StopBits = USART_StopBits_1;      // 1 位停止位
    USART_InitStructure.USART_Parity = USART_Parity_No;         // 无校验
    USART_InitStructure.USART_Mode = USART_Mode_Tx | USART_Mode_Rx;  // 收发模式
    USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;  // 无硬件流控
    
    USART_Init(USART1, &USART_InitStructure);
    
    // ==================== 使能 USART ====================
    USART_Cmd(USART1, ENABLE);
}
```

**常用配置组合**：

| 应用场景 | 波特率 | 数据位 | 停止位 | 校验 |
|---------|-------|--------|--------|------|
| PC 调试 | 115200 | 8 | 1 | 无 |
| 低速外设 | 9600 | 8 | 1 | 无 |
| 高可靠通信 | 9600 | 8 | 2 | 偶校验 |

---

### 4.3 USART 发送和接收

#### 发送函数

```c
/**
 * @brief 发送一个字节
 */
void USART_SendByte(USART_TypeDef* USARTx, uint8_t data) {
    USART_SendData(USARTx, data);  // 将数据写入数据寄存器
    while (USART_GetFlagStatus(USARTx, USART_FLAG_TXE) == RESET);  // 等待发送完成
}

/**
 * @brief 发送字符串
 */
void USART_SendString(USART_TypeDef* USARTx, const char* str) {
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
```

#### 接收函数（查询方式）

```c
uint8_t data;
if (USART_GetFlagStatus(USART1, USART_FLAG_RXNE) == SET) {
    // RXNE = 1，表示接收数据寄存器非空
    data = USART_ReceiveData(USART1);
    // 处理接收到的数据...
}
```

#### 接收函数（中断方式）

```c
void USART1_IRQHandler(void) {
    if (USART_GetITStatus(USART1, USART_IT_RXNE) != RESET) {
        uint8_t data = USART_ReceiveData(USART1);  // 读取数据（自动清除 RXNE）
        // 处理接收到的数据...
    }
}
```

---

### 4.4 USART 标志位详解

| 标志位 | 含义 | SET 时 | RESET 时 | 清除方式 |
|-------|------|--------|----------|---------|
| `USART_FLAG_RXNE` | 接收非空 | 有数据可读 | 没有数据 | 读 DR 寄存器 |
| `USART_FLAG_TXE` | 发送为空 | 可以写入新数据 | 上一个数据还在发送 | 写 DR 寄存器 |
| `USART_FLAG_TC` | 发送完成 | 数据已完全发送 | 还在发送 | 读 SR + 写 DR |

**RXNE 与 TC 的区别**：
- `RXNE`：接收数据寄存器非空（有数据可读）
- `TC`：发送完成（移位寄存器也发送完成）

---

### 4.5 波特率精度计算

USART 波特率由公式计算：

```
波特率 = 外设时钟 / (16 × USARTDIV)
```

**示例：USART1（72MHz）配置 115200 baud**

```
USARTDIV = 72MHz / (16 × 115200) = 39.0625
误差 = (39.0625 - 39) / 39 × 100% = 0.16%（精度足够）
```

**示例：USART2（36MHz）配置 115200 baud**

```
USARTDIV = 36MHz / (16 × 115200) = 19.53125
误差 = (19.53125 - 19.5) / 19.5 × 100% = 0.16%（精度足够）
```

**为什么 USART2 推荐用 9600 baud？**
- 36MHz 除以 115200 产生较大误差时，降低波特率可提高精度
- 低速外设（如传感器）通常使用 9600 baud

---

## 📊 ADC 模数转换

### 5.1 ADC 初始化

```c
void ADC1_Init(void) {
    ADC_InitTypeDef ADC_InitStructure;

    // ==================== 配置 ADC ====================
    ADC_InitStructure.ADC_Mode = ADC_Mode_Independent;          // 独立模式（单 ADC）
    ADC_InitStructure.ADC_ScanConvMode = DISABLE;               // 非扫描模式（单通道）
    ADC_InitStructure.ADC_ContinuousConvMode = DISABLE;         // 单次转换模式
    ADC_InitStructure.ADC_ExternalTrigConv = ADC_ExternalTrigConv_None;  // 软件触发
    ADC_InitStructure.ADC_DataAlign = ADC_DataAlign_Right;      // 右对齐（12 位数据从 bit0 开始）
    ADC_InitStructure.ADC_NbrOfChannel = 1;                     // 规则通道数量 = 1
    
    ADC_Init(ADC1, &ADC_InitStructure);

    // ==================== ADC 上电 ====================
    ADC_Cmd(ADC1, ENABLE);
    Delay_ms(1);  // 等待 ADC 稳定（至少 1ms）

    // ==================== ADC 校准 ====================
    ADC_ResetCalibration(ADC1);                        // 复位校准
    while (ADC_GetResetCalibrationStatus(ADC1));       // 等待复位完成
    
    ADC_StartCalibration(ADC1);                        // 开始校准
    while (ADC_GetCalibrationStatus(ADC1));            // 等待校准完成
}
```

---

### 5.2 ADC 采样函数

```c
uint16_t ADC1_ReadChannel(uint8_t channel) {
    // ==================== 配置通道和采样时间 ====================
    ADC_RegularChannelConfig(
        ADC1,                          // ADC 模块
        channel,                       // 通道号（如 11 = PC1）
        1,                             // 规则序列位置（第 1 个）
        ADC_SampleTime_239Cycles5      // 采样时间（239.5 周期，最稳定）
    );

    // ==================== 启动软件转换 ====================
    ADC_SoftwareStartConvCmd(ADC1, ENABLE);

    // ==================== 等待转换完成 ====================
    while (ADC_GetFlagStatus(ADC1, ADC_FLAG_EOC) == RESET);

    // ==================== 读取转换结果 ====================
    return ADC_GetConversionValue(ADC1);  // 返回 12 位数据（0~4095）
}
```

---

### 5.3 ADC 采样时间选择

STM32F103 ADC 采样时间选项：

| 宏定义 | 周期数 | 转换时间（@12MHz） | 适用场景 |
|-------|-------|-------------------|---------|
| `ADC_SampleTime_1Cycles5` | 1.5 | 0.125 μs | 低阻抗信号（如芯片输出） |
| `ADC_SampleTime_7Cycles5` | 7.5 | 0.625 μs | 中等阻抗 |
| `ADC_SampleTime_13Cycles5` | 13.5 | 1.125 μs | 中等阻抗 |
| `ADC_SampleTime_28Cycles5` | 28.5 | 2.375 μs | 中等阻抗 |
| `ADC_SampleTime_41Cycles5` | 41.5 | 3.458 μs | 中高阻抗 |
| `ADC_SampleTime_55Cycles5` | 55.5 | 4.625 μs | 高阻抗 |
| `ADC_SampleTime_71Cycles5` | 71.5 | 5.958 μs | 高阻抗 |
| `ADC_SampleTime_239Cycles5` ⭐ | 239.5 | 19.958 μs | **电位器、高阻抗传感器** |

**为什么电位器需要长采样时间？**
- 电位器输出阻抗高（几千欧 ~ 几十千欧）
- ADC 内部采样电容需要更长时间充电到输入电压
- 短采样时间会导致充电不足，读数偏低

**总转换时间**：
```
总转换时间 = 采样时间 + 12.5 周期（ADC 转换时间）
示例：239.5 + 12.5 = 252 周期 = 252 / 12MHz = 21 μs
```

---

### 5.4 ADC 数据转换

```c
// 读取原始值（12 位，0~4095）
uint16_t raw = ADC1_ReadChannel(11);  // 通道 11 = PC1

// 转换为电压（毫伏）
uint32_t mv = (uint32_t)raw * 3300U / 4095U;  // 3.3V = 3300mV

// 转换为百分比
uint32_t percent = (uint32_t)raw * 100U / 4095U;

// 发送到串口
char buf[64];
snprintf(buf, sizeof(buf), "ADC=%u, %lumV (%lu%%)\r\n", 
         (unsigned)raw, (unsigned long)mv, (unsigned long)percent);
USART_SendString(USART1, buf);
```

---

### 5.5 ADC 通道映射表

| 通道号 | 引脚 | 通道号 | 引脚 |
|-------|------|-------|------|
| ADC_Channel_0 | PA0 | ADC_Channel_8 | PB0 |
| ADC_Channel_1 | PA1 | ADC_Channel_9 | PB1 |
| ADC_Channel_2 | PA2 | ADC_Channel_10 | PC0 |
| ADC_Channel_3 | PA3 | ADC_Channel_11 | **PC1** ⭐ |
| ADC_Channel_4 | PA4 | ADC_Channel_12 | PC2 |
| ADC_Channel_5 | PA5 | ADC_Channel_13 | PC3 |
| ADC_Channel_6 | PA6 | ADC_Channel_14 | PC4 |
| ADC_Channel_7 | PA7 | ADC_Channel_15 | PC5 |

---

## 🔧 常用工具函数

### 6.1 延时函数

```c
/**
 * @brief 精确毫秒延时（基于 SysTick）
 */
void Delay_ms(uint32_t ms) {
    SysTick_Config(SystemCoreClock / 1000);  // 1ms 中断
    
    for (uint32_t i = 0; i < ms; i++) {
        while ((SysTick->CTRL & SysTick_CTRL_COUNTFLAG_Msk) == 0);
    }
    
    SysTick->CTRL = 0;  // 关闭 SysTick
}

/**
 * @brief 微秒延时（基于循环计数，精度较低）
 */
void Delay_us(uint32_t us) {
    // 72MHz 下，1us ≈ 72 次循环
    uint32_t count = us * 72 / 4;  // 除以 4 补偿循环指令周期
    while (count--);
}
```

---

### 6.2 LED 控制封装

```c
#define LED_ON(port, pin)   GPIO_ResetBits((port), (pin))
#define LED_OFF(port, pin)  GPIO_SetBits((port), (pin))

void LED_AllOff(void) {
    GPIO_SetBits(GPIOB, GPIO_Pin_0 | GPIO_Pin_1 | GPIO_Pin_5);
}

void LED_BlinkOnce(uint16_t delay_ms) {
    LED_ON(GPIOB, GPIO_Pin_0);
    Delay_ms(delay_ms);
    LED_OFF(GPIOB, GPIO_Pin_0);
}
```

---

## 📋 SPL 与寄存器对照表

### 时钟配置

| 功能 | 寄存器操作 | SPL 库函数 |
|-----|-----------|-----------|
| 使能 HSE | `RCC->CR \|= RCC_CR_HSEON` | `RCC_HSEConfig(RCC_HSE_ON)` |
| 等待 HSE | `while (!(RCC->CR & RCC_CR_HSERDY))` | `RCC_WaitForHSEStartUp()` |
| 配置 PLL | `RCC->CFGR \|= RCC_CFGR_PLLSRC_HSE \| RCC_CFGR_PLLMULL9` | `RCC_PLLConfig()` |
| 使能 GPIOA | `RCC->APB2ENR \|= RCC_APB2ENR_IOPAEN` | `RCC_APB2PeriphClockCmd()` |

### GPIO 配置

| 功能 | 寄存器操作 | SPL 库函数 |
|-----|-----------|-----------|
| 配置输出模式 | `GPIOB->CRL = (GPIOB->CRL & ~0xF) \| 0x2` | `GPIO_Init()` |
| 置位 | `GPIOB->BSRR = GPIO_Pin_0` | `GPIO_SetBits()` |
| 清零 | `GPIOB->BRR = GPIO_Pin_0` | `GPIO_ResetBits()` |
| 读取 | `GPIOA->IDR & GPIO_Pin_0` | `GPIO_ReadInputDataBit()` |

### 定时器配置

| 功能 | 寄存器操作 | SPL 库函数 |
|-----|-----------|-----------|
| 使能时钟 | `RCC->APB1ENR \|= RCC_APB1ENR_TIM6EN` | `RCC_APB1PeriphClockCmd()` |
| 配置 ARR | `TIM6->ARR = 9999` | `TIM_TimeBaseInit()` |
| 配置 PSC | `TIM6->PSC = 7199` | `TIM_TimeBaseInit()` |
| 使能中断 | `TIM6->DIER \|= TIM_DIER_UIE` | `TIM_ITConfig()` |
| 启动定时器 | `TIM6->CR1 \|= TIM_CR1_CEN` | `TIM_Cmd()` |

### USART 配置

| 功能 | 寄存器操作 | SPL 库函数 |
|-----|-----------|-----------|
| 使能时钟 | `RCC->APB2ENR \|= RCC_APB2ENR_USART1EN` | `RCC_APB2PeriphClockCmd()` |
| 配置波特率 | `USART1->BRR = 625` | `USART_Init()` |
| 发送数据 | `USART1->DR = data` | `USART_SendData()` |
| 读取数据 | `data = USART1->DR` | `USART_ReceiveData()` |
| 等待发送 | `while (!(USART1->SR & USART_SR_TXE))` | `USART_GetFlagStatus()` |

### ADC 配置

| 功能 | 寄存器操作 | SPL 库函数 |
|-----|-----------|-----------|
| 使能时钟 | `RCC->APB2ENR \|= RCC_APB2ENR_ADC1EN` | `RCC_APB2PeriphClockCmd()` |
| 上电 | `ADC1->CR2 \|= ADC_CR2_ADON` | `ADC_Cmd()` |
| 开始转换 | `ADC1->CR2 \|= ADC_CR2_SWSTART` | `ADC_SoftwareStartConvCmd()` |
| 读取结果 | `data = ADC1->DR` | `ADC_GetConversionValue()` |

---

## 🎯 典型 main 函数模板

### LED 闪烁 + 按键控制定时器

```c
#include "stm32f10x.h"

void SystemClock_Config(void);
void GPIO_Init_All(void);
void TIM6_Init(void);
void Delay_ms(uint32_t ms);

int main(void) {
    SystemClock_Config();  // 系统时钟配置（72MHz）
    GPIO_Init_All();       // GPIO 初始化
    TIM6_Init();           // 定时器初始化
    
    uint8_t timer_running = 0;
    
    while (1) {
        // 检测按键（PA0）
        if (GPIO_ReadInputDataBit(GPIOA, GPIO_Pin_0) == 0) {
            Delay_ms(20);  // 消抖
            if (GPIO_ReadInputDataBit(GPIOA, GPIO_Pin_0) == 0) {
                timer_running = !timer_running;
                
                if (timer_running) {
                    TIM_Cmd(TIM6, ENABLE);  // 启动定时器
                } else {
                    TIM_Cmd(TIM6, DISABLE);  // 停止定时器
                }
                
                while (GPIO_ReadInputDataBit(GPIOA, GPIO_Pin_0) == 0);  // 等待释放
            }
        }
    }
    
    return 0;
}
```

### USART 调试 + ADC 采样

```c
#include "stm32f10x.h"
#include <stdio.h>

void SystemClock_Config(void);
void GPIO_Init_All(void);
void USART1_Init(uint32_t baudrate);
void ADC1_Init(void);
uint16_t ADC1_ReadChannel(uint8_t channel);
void Delay_ms(uint32_t ms);

int main(void) {
    SystemClock_Config();
    GPIO_Init_All();
    USART1_Init(115200);
    ADC1_Init();
    
    printf("=== ADC Sampling Demo ===\r\n");
    
    char buf[64];
    while (1) {
        uint16_t raw = ADC1_ReadChannel(11);  // PC1 = 通道 11
        uint32_t mv = (uint32_t)raw * 3300U / 4095U;
        
        snprintf(buf, sizeof(buf), "ADC=%u, %lumV\r\n", (unsigned)raw, (unsigned long)mv);
        printf(buf);
        
        Delay_ms(200);
    }
    
    return 0;
}
```

---

## 📖 附录：常见问题

### Q1：为什么 Flash 等待周期必须配置？
**A**：当系统时钟 > 48MHz 时，CPU 执行速度快于 Flash 读取速度，必须增加等待周期，否则会读取错误数据导致系统崩溃。

### Q2：为什么 USART 需要使能 AFIO 时钟？
**A**：AFIO（Alternate Function I/O）管理引脚复用功能，USART/SPI/I2C 等外设都需要 AFIO 配置引脚映射。

### Q3：为什么 ADC 采样电位器需要长采样时间？
**A**：电位器输出阻抗高（几千欧），ADC 内部采样电容充电慢，需要 239.5 周期才能充电到准确电压。

### Q4：为什么 APB1 定时器时钟是 72MHz 而不是 36MHz？
**A**：当 APB1 预分频系数 ≠ 1 时，定时器时钟自动 ×2，所以 TIM2~7 的输入时钟 = 36MHz × 2 = 72MHz。

### Q5：如何选择推挽输出还是开漏输出？
**A**：
- 推挽输出：能主动驱动高低电平，用于 LED、继电器等
- 开漏输出：只能拉低，高电平需外部上拉，用于 I2C、LED（需上拉）

---

**📌 笔记更新日期**：2025-01-20  
**📌 适用芯片**：STM32F103C8T6 / STM32F103RCT6  
**📌 开发环境**：PlatformIO + STM32 SPL 库

---

**🔗 相关文件**：
- `lab2_3_spl_example.c`：SPL 库风格 4 LED 控制示例
- `lab3_spl_example.c`：定时器中断示例
- `lab4_spl_example.c`：ADC 采样 + USART 输出示例
