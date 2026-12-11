#ifndef __FOC_H__
#define __FOC_H__

#include "tim.h"

#define FOC_U_HTIM        &htim1
#define FOC_U_CHANNEL     TIM_CHANNEL_1
#define FOC_U_COMPARE_MAX (8400 - 1)
#define FOC_V_HTIM        &htim1
#define FOC_V_CHANNEL     TIM_CHANNEL_2
#define FOC_V_COMPARE_MAX (8400 - 1)
#define FOC_W_HTIM        &htim1
#define FOC_W_CHANNEL     TIM_CHANNEL_3
#define FOC_W_COMPARE_MAX (8400 - 1)

#define FOC_VOLTAGE_POWER 12.0f
#define FOC_VOLTAGE_MAX   12.0f

#define FOC_PI 3.1415926f

#define FOC_CONSTRAIN(x, min, max) \
  ((x) < (min) ? (min) : ((x) > (max) ? (max) : (x)))

// typedef struct {
//   float target_angle;
//   float target_speed;
//   float Uq;
//   float Ud;
// } Foc_TypeDef;

void foc_init(void);
void foc_loop(void);
#endif