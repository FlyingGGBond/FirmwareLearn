#ifndef __ANGLE_CALCULATE_H__
#define __ANGLE_CALCULATE_H__

#include <stdint.h>
#include <string.h>

#include "time.h"

#ifdef __cplusplus
extern "C" {
#endif

#define ANGLE_COUNT_TYPE      uint16_t
#define ANGLE_TIME_TYPE       uint32_t
#define ANGLE_GET_US()        (time_get_us())
#define ANGLE_DEG_TO_RAD(deg) ((deg) * 0.0174532925f)
#define ANGLE_RAD_TO_DEG(rad) ((rad) * 57.2957795f)

// 角度分辨率，单位：度
#define ANGLE_RES_DEG 0.0879f
// 最大圈数,受限于float精度，±1000圈时float精度的≈0.0215，±2000圈时float精度≈0.0429
#define ANGLE_TURN_COUNT_MAX 1000

// 最小/大计算时间间隔，单位：微秒
#define ANGLE_CALC_US_MIN 2000U
#define ANGLE_CALC_US_MAX 100000U
// 滑动滤波窗口长度
#define ANGLE_HIST_MAX 10U

typedef enum {
    ANGLE_OK = 0,
    ANGLE_ERR_NULL = -1,
    ANGLE_ERR_TIME_SHORT = -2,
    ANGLE_ERR_TIME_LONG = -3,
} Angle_StatusTypeDef;

// 外部接口数据结构体
typedef struct {
  float angle_deg;              // 角度
  float angle_rad;              // 弧度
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
} Angle_externalDataTypeDef;

// 内部过程变量
typedef struct {
  int16_t turn_count;           // 圈数  
  float speed_history[ANGLE_HIST_MAX];  // 数据滤波滑动窗口
  ANGLE_COUNT_TYPE speed_history_index;          // 数据滤波窗口，新数据索引
  ANGLE_COUNT_TYPE speed_history_count;          // 数据滤波窗口，当前数据量
  float deg_last;                       // 上次角度数据
  ANGLE_TIME_TYPE last_time;            // 上次计算时间，单位：微秒
} Angle_InternalDataTypeDef;

typedef struct {
  Angle_externalDataTypeDef extdata;
  Angle_InternalDataTypeDef intdata;
} Angle_DataTypeDef;

int8_t angle_process_deg(Angle_DataTypeDef* data, float deg);

#ifdef __cplusplus
}
#endif

#endif