/**
  ******************************************************************************
  * @file    bsp_time.h
  * @brief   微秒级时间服务（BSP 板级支持包，基于 TIM7 自由运行计数器）
  *
  *  提供微秒级时间基准，供各模块做非阻塞超时判定。
  *  TIM7 配置为 1MHz 计数（84MHz 定时器时钟 / 84 预分频），
  *  计数器 0~65535 自由回绕，bsp_time_get_us() 直接读取 CNT 计数值。
  ******************************************************************************
  */
#ifndef __BSP_TIME_H__
#define __BSP_TIME_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "tim.h"

/**
  * @brief 时间服务实例类型
  */
typedef struct
{
  TIM_HandleTypeDef *htim;   /* 定时器句柄 */
} bsp_time_t;

/**
  * @brief  初始化微秒级时间基准（启动 TIM7 自由运行计数）
  * @retval None
  */
void bsp_time_init(void);

/**
  * @brief  获取当前微秒计数（0 ~ 65535，65.536ms 回绕）
  * @retval 当前计数值，单位 us
  */
uint32_t bsp_time_get_us(void);

#ifdef __cplusplus
}
#endif

#endif /* __BSP_TIME_H__ */
