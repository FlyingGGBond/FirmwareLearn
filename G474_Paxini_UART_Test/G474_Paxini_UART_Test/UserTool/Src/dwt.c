// #include "core_cm4.h"
#include "dwt.h"
// 初始化DWT周期计数器，main开头调用一次
void DWT_Init(void) {
  CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
  DWT->CYCCNT = 0;
  DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
}

// 获取当前CPU周期计数值
uint32_t DWT_GetCycle(void) { return DWT->CYCCNT; }
// 计算微秒耗时，freq=170000000
float DWT_CalcTimeUs(uint32_t start, uint32_t end, uint32_t freq) {
  uint32_t diff = end - start;
  return (float)diff / freq * 1000000.0f;
}