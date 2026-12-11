#include "angle_calculate.h"
#include <math.h>


/**
 * @brief  初始化角度数据结构体
 * @param  data: 角度数据结构体指针
 */
void angle_init(Angle_DataTypeDef* data) {
  if (data == NULL) {
    return;
  }
  memset(data, 0, sizeof(Angle_DataTypeDef));
  data->intdata.last_time = ANGLE_GET_US();
}

/**
 * @brief  写入角度数据,并计算速度,滤波,单位换算
 * @param  data: 角度数据结构体指针
 * @param  deg: 角度值
 */
int8_t angle_process_deg(Angle_DataTypeDef* data, float deg) {
  if (data == NULL) {
    return ANGLE_ERR_NULL;
  }  
  // 时间差处理
  ANGLE_TIME_TYPE now = ANGLE_GET_US();
  ANGLE_TIME_TYPE delta_time = now - data->intdata.last_time;
  // 时间间隔太小，非异常，不处理
  if (delta_time < ANGLE_CALC_US_MIN) {
    return ANGLE_ERR_TIME_SHORT;
  }
  // 时间间隔太大，更新所有数据
  else if (delta_time > ANGLE_CALC_US_MAX) {
    // 重置内部状态
    data->intdata.last_time = now;
    data->intdata.deg_last  = deg;
    data->intdata.speed_history_index = 0;
    data->intdata.speed_history_count = 0;
    // 速度窗口数组清零
    memset(data->intdata.speed_history, 0, sizeof(data->intdata.speed_history));

    // 更新绝对角度
    data->extdata.angle_deg = deg;
    data->extdata.angle_rad = ANGLE_DEG_TO_RAD(deg);

    // 所有速度清零
    data->extdata.speed_deg_us         = 0.0f;
    data->extdata.speed_deg_us_filtered    = 0.0f;
    data->extdata.speed_deg_ms_filtered    = 0.0f;
    data->extdata.speed_deg_s_filtered     = 0.0f;
    data->extdata.speed_rad_us_filtered    = 0.0f;
    data->extdata.speed_rad_ms_filtered    = 0.0f;
    data->extdata.speed_rad_s_filtered     = 0.0f;
    data->extdata.speed_rpm_filtered       = 0.0f;

    return ANGLE_ERR_TIME_LONG;
}
  data->intdata.last_time = now;
  
  // 角度差处理
  float delta_deg_abs = fabs(deg - data->intdata.deg_last);
  float delta_deg = 0.0f;
  data->extdata.angle_deg = deg;
  data->extdata.angle_rad = ANGLE_DEG_TO_RAD(data->extdata.angle_deg);  
  // 去除数据毛刺，并特化首次数据处理
  if (delta_deg_abs > ANGLE_RES_DEG && data->intdata.speed_history_count != 0) {
    delta_deg = deg - data->intdata.deg_last;    
    // 更新历史角度
    data->intdata.deg_last = deg;

  }
  // 圈数处理
  if (delta_deg > 180.0f) {
    delta_deg -= 360.0f;
    data->intdata.turn_count--;
  } else if (delta_deg < -180.0f) {
    delta_deg += 360.0f;
    data->intdata.turn_count++;
  }

  if(data->intdata.turn_count > ANGLE_TURN_COUNT_MAX) {
    data->intdata.turn_count = ANGLE_TURN_COUNT_MAX;
  } else if(data->intdata.turn_count < -ANGLE_TURN_COUNT_MAX) {
    data->intdata.turn_count = -ANGLE_TURN_COUNT_MAX;
  }
  // 计算速度原始数据
  data->extdata.speed_deg_us = delta_deg / delta_time;
  // 数据滤波(滑动窗口均值滤波)
  data->intdata.speed_history[data->intdata.speed_history_index] = data->extdata.speed_deg_us;
  if (data->intdata.speed_history_count < ANGLE_HIST_MAX) {
    data->intdata.speed_history_count++;  // 窗口未填满，数据量增加1
  }  
  float data_sum = 0.0f;
  for (ANGLE_COUNT_TYPE i = 0; i < data->intdata.speed_history_count; i++) {
    data_sum += data->intdata.speed_history[i];
  }
  data->extdata.speed_deg_us_filtered = data_sum / data->intdata.speed_history_count;

  data->intdata.speed_history_index++;  // 准备下一个新数据索引
  if (data->intdata.speed_history_index >= ANGLE_HIST_MAX) {
    data->intdata.speed_history_index = 0;  // 索引限制范围
  }
  // 单位换算
  data->extdata.angle_deg_continuous = data->extdata.angle_deg + data->intdata.turn_count * 360.0f;
  data->extdata.angle_rad_continuous = ANGLE_DEG_TO_RAD(data->extdata.angle_deg_continuous);
  data->extdata.speed_deg_ms_filtered = data->extdata.speed_deg_us_filtered * 1000.0f;
  data->extdata.speed_deg_s_filtered = data->extdata.speed_deg_ms_filtered * 1000.0f;
  data->extdata.speed_rad_us_filtered =
      data->extdata.speed_deg_us_filtered * ANGLE_DEG_TO_RAD(1.0f);
  data->extdata.speed_rad_ms_filtered =
      data->extdata.speed_deg_ms_filtered * ANGLE_DEG_TO_RAD(1.0f);
  data->extdata.speed_rad_s_filtered =
      data->extdata.speed_deg_s_filtered * ANGLE_DEG_TO_RAD(1.0f);
  data->extdata.speed_rpm_filtered = data->extdata.speed_deg_s_filtered / 6.0f;

  return ANGLE_OK;
}
