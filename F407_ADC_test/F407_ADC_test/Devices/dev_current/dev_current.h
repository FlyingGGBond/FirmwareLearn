/**
  ******************************************************************************
  * @file    dev_current.h
  * @brief   电流采集模块对外接口（设备驱动层）
  *
  *  基于 INA240 电流检测放大器 + 采样电阻，从 bsp_adc_scan 采集层读取原始值，
  *  换算为电流并做一阶低通滤波。支持多路 INA240 实例，结果写入 dev_current_data[]。
  ******************************************************************************
  */
#ifndef __DEV_CURRENT_H__
#define __DEV_CURRENT_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"
#include "bsp_adc_scan.h"

/* ============================ 配置宏（按需修改） ============================ */

/* 支持的电流采样路数（INA240 数量） */
#define DEV_CURRENT_INSTANCE_MAX   (4U)

/* 电流检测硬件参数（各路共用；若各路采样电阻/增益不同，需改为每实例配置） */
#define DEV_CURRENT_SHUNT_RESISTANCE_OHM   (0.1f)   /* 采样电阻 R100 = 100 mΩ */
#define DEV_CURRENT_AMP_GAIN               (20.0f)  /* INA240-A1 增益 20 V/V */

/* 电流灵敏度 = 采样电阻 × 增益，单位 V/A */
#define DEV_CURRENT_SENSITIVITY_V_PER_A  (DEV_CURRENT_SHUNT_RESISTANCE_OHM * DEV_CURRENT_AMP_GAIN)

/* ADC 满量程（12 位分辨率） */
#define DEV_CURRENT_ADC_FULL_SCALE   (4095.0f)

/* VREFINT 位置（单一配置，供所有电流通道共用，反推实际 VDDA 校准电压换算） */
#define DEV_CURRENT_VREFINT_ADC_ID          (0U)     /* VREFINT 所在 ADC（0 = ADC1） */
#define DEV_CURRENT_VREFINT_CHANNEL_INDEX   (3U)     /* VREFINT 在 DMA 缓冲中的下标 */
#define DEV_CURRENT_VREFINT_ENABLE          (1U)     /* 1 = 实时采集 VREFINT 校准；0 = 用默认 VDDA */

/* VREFINT 出厂校准值地址（见 RM0090）、校准时 VDDA 及默认 VDDA */
#define DEV_CURRENT_VREFINT_CAL_ADDR   ((uint16_t *)0x1FFF7A2AU)
#define DEV_CURRENT_VDDA_CAL_MV        (3300U)   /* 出厂校准时 VDDA = 3.3 V */
#define DEV_CURRENT_VDDA_DEFAULT_V     (3.3f)    /* VREFINT 未启用时使用的默认 VDDA，单位 V */

/* 一阶低通滤波系数，范围 0.0~1.0，越小滤波越强、响应越慢 */
#define DEV_CURRENT_FILTER_ALPHA   (0.2f)

/* 零点标定采样次数（电流为 0A 时多次采样求平均） */
#define DEV_CURRENT_ZERO_CAL_SAMPLES   (8U)

/* ============================ 类型定义 ============================ */

/**
  * @brief 电流模块操作结果（函数返回值）
  */
typedef enum
{
  DEV_CURRENT_OK = 0,          /* 操作成功 */
  DEV_CURRENT_ERR_NOT_INIT,    /* 模块未初始化 */
  DEV_CURRENT_ERR_ADC          /* ADC 读取失败 */
} dev_current_status_t;

/**
  * @brief 单路电流采集结果（由 dev_current_loop 周期性刷新）
  */
typedef struct
{
  bsp_adc_scan_raw_t raw;     /* 电流通道原始 ADC 值 */
  float voltage;              /* 采样电压，单位 V */
  float current;              /* 电流，单位 A，双向（可正可负） */
  float current_filtered;     /* 滤波后电流，单位 A */
} dev_current_data_t;

/* ============================ 对外接口 ============================ */

/* 全局电流数据数组：dev_current_data[i] 对应第 i 路 INA240，由 dev_current_loop 刷新 */
extern dev_current_data_t dev_current_data[DEV_CURRENT_INSTANCE_MAX];

/**
  * @brief  初始化电流采集模块：对每路启用的 INA240 做零点标定
  * @retval dev_current_status_t  见 dev_current_status_t 定义
  */
dev_current_status_t dev_current_init(void);

/**
  * @brief  电流采集循环处理：刷新所有启用实例到 dev_current_data（非阻塞）
  * @retval dev_current_status_t  见 dev_current_status_t 定义
  */
dev_current_status_t dev_current_loop(void);

#ifdef __cplusplus
}
#endif

#endif /* __DEV_CURRENT_H__ */
