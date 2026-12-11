// time.h
#ifndef __TIME_H
#define __TIME_H
#include "tim.h"

#define TIM_HANDLEL &htim7

typedef struct {
  TIM_HandleTypeDef* htim;
  // uint32_t time_us;
} Time_TypeDef;

void time_init(void);
uint32_t time_get_us(void);

#endif
