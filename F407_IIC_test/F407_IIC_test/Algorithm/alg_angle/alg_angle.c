/**
  ******************************************************************************
  * @file    alg_angle.c
  * @brief   角度数据处理算法实现
  ******************************************************************************
  */
#include "alg_angle.h"
#include <stddef.h>

#define ALG_ANGLE_DEG_TO_RAD(deg)  ((deg) * 0.0174532925f)

/**
  * @brief  一阶低通滤波（独立封装，后续更换滤波方法仅需改此函数及调用处）
  * @param  input  当前输入
  * @param  prev   上一拍滤波输出
  * @retval 滤波后值
  */
static float alg_angle_lowpass(float input, float prev)
{
  return ALG_ANGLE_FILTER_ALPHA * input + (1.0f - ALG_ANGLE_FILTER_ALPHA) * prev;
}

/**
  * @brief  初始化角度处理上下文（清零）
  * @param  a  上下文指针
  * @retval None
  */
void alg_angle_init(alg_angle_t *a)
{
  if (a == NULL)
  {
    return;
  }
  *a = (alg_angle_t){0};
}

/**
  * @brief  喂入一个角度采样，计算滤波角度、速度、圈数并做单位换算
  * @param  a            上下文指针
  * @param  angle_deg    原始角度（度，0~360）
  * @param  timestamp_us 采样时刻（us 计数值）
  * @retval 0=正常；1=参数为空；2=时间异常（首帧/间隔过大）
  */
int8_t alg_angle_update(alg_angle_t *a, float angle_deg, uint16_t timestamp_us)
{
  float delta_deg;
  float speed_deg_us;
  float data_sum;
  uint16_t delta_time;
  uint8_t i;

  if (a == NULL)
  {
    return 1;
  }

  /* 首帧：仅初始化历史角度与时间，不计算速度，避免初值 0 造成的速度/圈数突变 */
  if (a->initialized == 0U)
  {
    a->angle_deg = angle_deg;
    a->angle_rad = ALG_ANGLE_DEG_TO_RAD(angle_deg);
    a->angle_deg_filtered = angle_deg;
    a->angle_rad_filtered = a->angle_rad;
    a->filter_prev = angle_deg;
    a->deg_last = angle_deg;
    a->last_time = timestamp_us;
    a->initialized = 1U;
    return 2;
  }

  /* 原始角度（滤波前，对外可见便于调试） */
  a->angle_deg = angle_deg;
  a->angle_rad = ALG_ANGLE_DEG_TO_RAD(angle_deg);

  /* 角度一阶低通滤波 */
  a->angle_deg_filtered = alg_angle_lowpass(angle_deg, a->filter_prev);
  a->filter_prev = a->angle_deg_filtered;
  a->angle_rad_filtered = ALG_ANGLE_DEG_TO_RAD(a->angle_deg_filtered);

  /* 时间差（16bit 回绕安全） */
  delta_time = (uint16_t)(timestamp_us - a->last_time);
  a->last_time = timestamp_us;

  /* 时间异常（间隔过大），本次不更新速度 */
  if (delta_time == 0U || delta_time > ALG_ANGLE_US_MAX)
  {
    return 2;
  }

  /* 角度差 + 圈数回绕处理（以原始角度计算速度，避免滤波相位滞后） */
  delta_deg = angle_deg - a->deg_last;
  a->deg_last = angle_deg;
  if (delta_deg > 180.0f)
  {
    delta_deg -= 360.0f;
    a->turn_count--;
  }
  else if (delta_deg < -180.0f)
  {
    delta_deg += 360.0f;
    a->turn_count++;
  }

  /* 原始速度（度/微秒） */
  speed_deg_us = delta_deg / (float)delta_time;
  a->speed_deg_us = speed_deg_us;

  /* 速度滑动窗口均值滤波 */
  a->speed_history[a->speed_history_index] = speed_deg_us;
  data_sum = 0.0f;
  for (i = 0U; i < a->speed_history_count; i++)
  {
    data_sum += a->speed_history[i];
  }
  a->speed_deg_us_filtered = data_sum / (float)a->speed_history_count;

  if (a->speed_history_count < ALG_ANGLE_HIST_MAX)
  {
    a->speed_history_count++;
  }
  a->speed_history_index++;
  if (a->speed_history_index >= ALG_ANGLE_HIST_MAX)
  {
    a->speed_history_index = 0U;
  }

  /* 单位换算 */
  a->speed_deg_s = a->speed_deg_us_filtered * 1000000.0f;
  a->speed_rad_s = a->speed_deg_s * ALG_ANGLE_DEG_TO_RAD(1.0f);
  a->speed_rpm = a->speed_deg_s / 6.0f;

  /* 连续角度（含圈数） */
  a->angle_deg_continuous = a->angle_deg + (float)a->turn_count * 360.0f;
  a->angle_rad_continuous = a->angle_rad + (float)a->turn_count * ALG_ANGLE_DEG_TO_RAD(360.0f);

  return 0;
}
