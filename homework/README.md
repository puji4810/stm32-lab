# 作业一（HW1）

本目录实现作业一的三个小题（1-1 / 1-2 / 1-3），使用 STM32Cube HAL（尽量不直接写寄存器）。

由于你实际板子只有 1 个 LED + 1 个 KEY，这里用“虚拟 4 灯 4 键”方式演示：

- LED：默认按 `LED1..LED4` 逻辑控制；如硬件只有 1 个 LED，可仅观察 LED1 的变化即可
- KEY：按下同一个物理按键，会依次被当作 `KEY1 -> KEY2 -> KEY3 -> KEY4 -> ...`（循环）

## 编译方式（PlatformIO）

- `pio run -e hw1_1`：1-1 按键翻转 LED1
- `pio run -e hw1_2`：1-2 4 个 LED 跑马灯（流水）
- `pio run -e hw1_3`：1-3 4 个 KEY 控制 4 个 LED（虚拟按键循环）

如需改成真实引脚映射/按键电平，修改 `homework/common/bsp.h` 里的配置宏即可。

## 作业二（HW2）

- `pio run -e hw2_1`：2-1 USART1 接收中断统计长度并回传
- `pio run -e hw2_2`：2-2 外部中断（EXTI）按键控 LED（虚拟 4 键）
- `pio run -e hw2_3`：2-3 两板串口协议控对方 LED（USART2 互联，协议为 '1'..'4'）

## 作业三（HW3）

- `pio run -e hw3`：电脑通过 USART1 发送字符控制 4 个 LED 亮灭/翻转

## 作业四（HW4）

- `pio run -e hw4_1`：使用 TIM6 基本定时器中断实现 1s 间隔流水/状态反转

## 作业五（HW5）

- `pio run -e hw5_1`：ADC 采样 12 次，去掉最大/最小后对剩余 10 次求平均（除以 10）
