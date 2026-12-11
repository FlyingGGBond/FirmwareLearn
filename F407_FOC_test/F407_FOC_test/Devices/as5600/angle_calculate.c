#include "angle_calculate.h"

/**
 * @brief  写入角度数据,并计算速度,滤波,单位换算
 * @param  data: 角度数据结构体指针
 * @param  deg: 角度值
 */
int8_t angle_process_deg(Angle_DataTypeDef* data, float deg) {
  if (data == NULL) {
    return -1;
  }
  // 记录角度数据
  data->angle_deg = deg;
  data->angle_rad = ANGLE_DEG_TO_RAD(data->angle_deg);
  // 时间差处理
  ANGLE_TIME_TYPE now = ANGLE_GET_US();
  ANGLE_TIME_TYPE delta_time = now - data->last_time;
  data->last_time = now;  // 更新历史时间戳
  // 时间异常，不计算速度
  if (delta_time > ANGLE_CALC_US_MAX) {
    return 2;
  }
  // 角度差处理
  float delta_deg = deg - data->deg_last;
  data->deg_last = deg;  // 更新历史角度
  if (delta_deg > 180.0f) {
    delta_deg -= 360.0f;
    data->turn_count--;
  } else if (delta_deg < -180.0f) {
    delta_deg += 360.0f;
    data->turn_count++;
  }
  // 计算速度原始数据
  data->speed_deg_us = delta_deg / delta_time;
  // 数据滤波(滑动窗口均值滤波)
  data->speed_history[data->speed_history_index] = data->speed_deg_us;
  float data_sum = 0.0f;
  for (uint8_t i = 0; i < data->speed_history_count; i++) {
    data_sum += data->speed_history[i];
  }
  data->speed_deg_us_filtered = data_sum / data->speed_history_count;
  if (data->speed_history_count < 10) {
    data->speed_history_count++;  // 窗口未填满，数据量增加1
  }
  data->speed_history_index++;  // 准备下一个新数据索引
  if (data->speed_history_index >= 10) {
    data->speed_history_index = 0;  // 索引限制范围
  }
  // 单位换算
  data->angle_deg_continuous = data->angle_deg + data->turn_count * 360.0f;
  data->angle_rad_continuous =
      data->angle_rad + data->turn_count * ANGLE_DEG_TO_RAD(360.0f);
  data->speed_deg_ms_filtered = data->speed_deg_us_filtered * 1000.0f;
  data->speed_deg_s_filtered = data->speed_deg_ms_filtered * 1000.0f;
  data->speed_rad_us_filtered =
      data->speed_deg_us_filtered * ANGLE_DEG_TO_RAD(1.0f);
  data->speed_rad_ms_filtered =
      data->speed_deg_ms_filtered * ANGLE_DEG_TO_RAD(1.0f);
  data->speed_rad_s_filtered =
      data->speed_deg_s_filtered * ANGLE_DEG_TO_RAD(1.0f);
  data->speed_rpm_filtered = data->speed_deg_ms_filtered * 500.0f / 3.0f;

  return 0;
}
