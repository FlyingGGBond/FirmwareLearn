/**
  ******************************************************************************
  * @file    alg_angle.h
  * @brief   角度数据处理算法（滤波、速度、圈数、单位换算）
  *
  *  与硬件无关的通用角度算法：输入原始角度（度），输出滤波角度、
  *  速度（°/s、rad/s、rpm）与连续角度（含圈数）。时间戳由调用方注入，
  *  本模块不依赖任何硬件/外设，可被任意层复用。
  ******************************************************************************
  */
#ifndef __ALG_ANGLE_H__
#define __ALG_ANGLE_H__

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

/* ============================ 配置宏 ============================ */

/* 角度一阶低通滤波系数，范围 0~1，越小滤波越强、响应越慢 */
#define ALG_ANGLE_FILTER_ALPHA  (0.2f)

/* 速度滑动均值滤波窗口长度 */
#define ALG_ANGLE_HIST_MAX      (10U)

/* 最大有效计算时间间隔（us），超过视为时间异常，本次不更新速度 */
#define ALG_ANGLE_US_MAX        (100000U)

/* ============================ 类型定义 ============================ */

/**
  * @brief 角度处理上下文（含对外结果与内部过程数据）
  */
typedef struct
{
  /* 原始角度（滤波前，对外可见，便于调试） */
  float angle_deg;               /* 原始角度，度，0~360 */
  float angle_rad;               /* 原始角度，弧度 */

  /* 滤波后角度 */
  float angle_deg_filtered;      /* 滤波后角度，度 */
  float angle_rad_filtered;      /* 滤波后角度，弧度 */

  /* 连续角度（含圈数累计） */
  int32_t turn_count;            /* 累计圈数（正反转带符号） */
  float angle_deg_continuous;    /* 连续角度，度（无 0/360 跳变） */
  float angle_rad_continuous;    /* 连续角度，弧度 */

  /* 速度 */
  float speed_deg_us;            /* 原始速度，度/微秒（未滤波，调试用） */
  float speed_deg_us_filtered;   /* 滤波后速度，度/微秒 */
  float speed_deg_s;             /* 滤波后速度，度/秒 */
  float speed_rad_s;             /* 滤波后速度，弧度/秒 */
  float speed_rpm;               /* 滤波后转速，转/分 */

  /* 内部过程数据 */
  float filter_prev;             /* 一阶低通滤波上一拍输出 */
  float deg_last;                /* 上次原始角度 */
  uint16_t last_time;            /* 上次采样时刻（us 计数值） */
  float speed_history[ALG_ANGLE_HIST_MAX];  /* 速度滑动窗口 */
  uint8_t speed_history_index;   /* 滑动窗口写入索引 */
  uint8_t speed_history_count;   /* 滑动窗口当前有效数据量 */
  uint8_t initialized;           /* 是否已完成首帧初始化 */
} alg_angle_t;

/* ============================ 对外接口 ============================ */

/**
  * @brief  初始化角度处理上下文（清零）
  * @param  a  上下文指针
  * @retval None
  */
void alg_angle_init(alg_angle_t *a);

/**
  * @brief  喂入一个角度采样，计算滤波角度、速度、圈数并做单位换算
  * @param  a            上下文指针
  * @param  angle_deg    原始角度（度，0~360）
  * @param  timestamp_us 采样时刻（us 计数值，16bit，相邻间隔须 < 65536us）
  * @retval 0=正常；1=参数为空；2=时间异常（首帧/间隔过大，本次不更新速度）
  */
int8_t alg_angle_update(alg_angle_t *a, float angle_deg, uint16_t timestamp_us);

#ifdef __cplusplus
}
#endif

#endif /* __ALG_ANGLE_H__ */
