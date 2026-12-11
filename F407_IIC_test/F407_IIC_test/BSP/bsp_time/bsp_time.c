/**
  ******************************************************************************
  * @file    bsp_time.c
  * @brief   微秒级时间服务实现
  ******************************************************************************
  */
#include "bsp_time.h"

/* ========================= 内部实例 ========================= */

static bsp_time_t s_time = {0};

/* ========================= 对外接口 ========================= */

void bsp_time_init(void)
{
  s_time.htim = &htim7;
  /* 仅需自由运行计数，无需更新中断，故使用 HAL_TIM_Base_Start */
  HAL_TIM_Base_Start(s_time.htim);
}

uint32_t bsp_time_get_us(void)
{
  return (uint32_t)__HAL_TIM_GET_COUNTER(s_time.htim);
}
