#ifndef __ANGLE_CALCULATE_H__
#define __ANGLE_CALCULATE_H__

#include "time.h"

#define ANGLE_TIME_TYPE       uint32_t
#define ANGLE_GET_US()        (time_get_us())
#define ANGLE_DEG_TO_RAD(deg) ((deg) * 0.0174532925f)
#define ANGLE_RAD_TO_DEG(rad) ((rad) * 57.2957795f)

// 最大计算时间间隔，单位：微秒
#define ANGLE_CALC_US_MAX 100000U
// 滑动滤波窗口长度
#define ANGLE_HIST_MAX 10U

typedef struct {
  // 接口数据
  float angle_deg;              // 角度
  float angle_rad;              // 弧度
  int16_t turn_count;           // 圈数
  float angle_deg_continuous;   // 角度，连续数据
  float angle_rad_continuous;   // 弧度，连续数据
  float speed_deg_us;           // 角度/微秒，原始计算数据
  float speed_deg_us_filtered;  // 角度/微秒，滤波后数据
  float speed_deg_ms_filtered;  // 角度/毫秒，滤波后数据
  float speed_deg_s_filtered;   // 角度/秒，滤波后数据
  float speed_rad_us_filtered;  // 弧度/微秒，滤波后数据
  float speed_rad_ms_filtered;  // 弧度/毫秒，滤波后数据
  float speed_rad_s_filtered;   // 弧度/秒，滤波后数据
  float speed_rpm_filtered;     // 转/分，滤波后数据

  // 计算过程数据
  float speed_history[ANGLE_HIST_MAX];  // 数据滤波滑动窗口
  uint8_t speed_history_index;          // 数据滤波窗口，新数据索引
  uint8_t speed_history_count;          // 数据滤波窗口，当前数据量
  float deg_last;                       // 上次角度数据
  ANGLE_TIME_TYPE last_time;            // 上次计算时间，单位：微秒
} Angle_DataTypeDef;

int8_t angle_process_deg(Angle_DataTypeDef* data, float deg);

#endif