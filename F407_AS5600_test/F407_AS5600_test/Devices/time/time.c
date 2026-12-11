#include "time.h"

Time_TypeDef time;

void time_init(void) {
  time.htim = TIM_HANDLEL;
  HAL_TIM_Base_Start_IT(time.htim);
}

uint32_t time_get_us(void) {
  return (uint32_t)__HAL_TIM_GET_COUNTER(time.htim);
}
