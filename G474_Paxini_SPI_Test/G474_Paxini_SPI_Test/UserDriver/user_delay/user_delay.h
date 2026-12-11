#ifndef __USER_DELAY_H__
#define __USER_DELAY_H__

#include "tim.h"

typedef struct {
  TIM_HandleTypeDef* htim;
  uint16_t start_cnt;
  uint16_t delay_cnt;
  uint8_t running;
} delay_us_t;

extern void Delay_Us_Init(delay_us_t* delay_us);
extern void Delay_Us_Start(delay_us_t* delay_us, uint16_t delay_cnt);
extern int8_t Delay_Us_IsDone(delay_us_t* delay_us);
extern void Delay_Us_Stop(delay_us_t* delay_us);

#endif
