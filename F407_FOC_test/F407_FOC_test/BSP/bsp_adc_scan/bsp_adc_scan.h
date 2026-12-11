/**
  ******************************************************************************
  * @file    bsp_adc_scan.h
  * @brief   多 ADC 采集层对外接口（BSP 板级支持包）
  *
  *  统一管理多个 ADC 的 DMA 循环采样，持有各设备的原始 ADC 数据，
  *  供上层设备驱动（如电流、电压、温度）按需读取，不关心具体物理量。
  ******************************************************************************
  */
#ifndef __BSP_ADC_SCAN_H__
#define __BSP_ADC_SCAN_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"

/* ============================ 配置宏（按需修改） ============================ */

/* 支持的最大 ADC 数量（对应 F407 的 ADC1/2/3） */
#define BSP_ADC_SCAN_MAX_ADC       (3U)

/* 单个 ADC 最大扫描通道数 */
#define BSP_ADC_SCAN_MAX_CHANNEL   (5U)

/* ============================ 类型定义 ============================ */

/**
  * @brief ADC 原始数据类型
  * @note  12/16 位 ADC 用 uint16_t；双 ADC 合并(ADC_CDR 32bit)或过采样超 16 位时改 uint32_t
  */
typedef uint16_t bsp_adc_scan_raw_t;

/**
  * @brief ADC 采集层操作结果（函数返回值）
  */
typedef enum
{
  BSP_ADC_SCAN_OK = 0,         /* 操作成功 */
  BSP_ADC_SCAN_ERR_NOT_INIT,   /* 模块未初始化 */
  BSP_ADC_SCAN_ERR_PARAM,      /* 参数非法 */
  BSP_ADC_SCAN_ERR_ADC         /* ADC/DMA 启动失败 */
} bsp_adc_scan_status_t;

/* ============================ 对外接口 ============================ */

/**
  * @brief  初始化 ADC 采集层：为配置表中所有启用的 ADC 启动 DMA 循环采样
  * @retval bsp_adc_scan_status_t  见 bsp_adc_scan_status_t 定义
  */
bsp_adc_scan_status_t bsp_adc_scan_init(void);

/**
  * @brief  读取指定 ADC 指定通道的最新原始采样值（非阻塞）
  * @param  adc_id   ADC 序号，0 ~ BSP_ADC_SCAN_MAX_ADC-1（对应配置表顺序）
  * @param  channel  通道下标，0 ~ 该 ADC 实际通道数-1
  * @param  value    输出参数：原始 ADC 值
  * @retval bsp_adc_scan_status_t  见 bsp_adc_scan_status_t 定义
  */
bsp_adc_scan_status_t bsp_adc_scan_get_raw(uint8_t adc_id, uint8_t channel,
                                           bsp_adc_scan_raw_t *value);

#ifdef __cplusplus
}
#endif

#endif /* __BSP_ADC_SCAN_H__ */
