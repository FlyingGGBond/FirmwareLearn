#ifndef GETTIME_H
#define GETTIME_H
#include "tim.h"

// 初始化定时器
void GetTime_Init(void);
// 获取当前定时器计数值，单位：微秒
uint16_t GetTime_GetCycle_Us(void);

#endif
