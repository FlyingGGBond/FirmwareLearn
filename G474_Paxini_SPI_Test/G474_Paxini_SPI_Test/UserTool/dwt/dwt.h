#ifndef DWT_H
#define DWT_H
#include <stdint.h>

#include "stm32g4xx_hal.h"
// 初始化DWT
void DWT_Init(void);
// 获取当前CPU周期计数值
uint32_t DWT_GetCycle(void);
// 计算微秒耗时，freq=170000000
float DWT_CalcTimeUs(uint32_t start, uint32_t end, uint32_t freq);

#endif