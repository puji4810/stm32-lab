#pragma once

#include "stm32f1xx_hal.h"

extern TIM_HandleTypeDef htim6;

// TIM6 basic timer: 1Hz update interrupt (1s interval)
void BSP_TIM6_Init_1Hz(void);

