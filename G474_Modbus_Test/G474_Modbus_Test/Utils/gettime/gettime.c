#include "gettime.h"

// 初始化定时器
void GetTime_Init(void) { HAL_TIM_Base_Start(&htim6); }
// 获取当前定时器计数值，单位：微秒
uint16_t GetTime_GetCycle_Us(void) { return TIM6->CNT; }
