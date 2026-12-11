/**
  ******************************************************************************
  * @file    bsp_adc_scan.c
  * @brief   多 ADC 采集层实现（BSP 板级支持包）
  ******************************************************************************
  */
#include "bsp_adc_scan.h"
#include "adc.h"

/* ========================= ADC 采样上下文 ========================= */

/**
  * @brief 单个 ADC 的采样上下文：一个 ADC = 一个 DMA 循环缓冲
  */
typedef struct
{
  ADC_HandleTypeDef *handle;                         /* ADC 句柄 */
  bsp_adc_scan_raw_t raw[BSP_ADC_SCAN_MAX_CHANNEL];  /* DMA 循环缓冲 */
  uint8_t  channel_count;                            /* 实际扫描通道数 */
  uint8_t  active;                                   /* 是否启用 */
} bsp_adc_scan_adc_t;

/* ========================= 配置表（按需修改） ========================= */

/**
  * @brief ADC 配置表：声明"用了哪些 ADC、每个扫几个通道"
  * @note  通道数必须与 CubeMX 生成的 adc.c 中 NbrOfConversion 一致。
  */
typedef struct
{
  ADC_HandleTypeDef *handle;
  uint8_t  channel_count;
  uint8_t  active;
} bsp_adc_scan_cfg_t;

static const bsp_adc_scan_cfg_t s_adc_cfg[BSP_ADC_SCAN_MAX_ADC] =
{
  { &hadc1, 4U, 1U },   /* ADC1：4 通道（CH0/CH1/温度/VREFINT） */
  { &hadc2, 2U, 1U },   /* ADC2：2 通道（CH10/CH11） */
  { &hadc3, 2U, 1U }    /* ADC3：2 通道（CH12/CH13） */
};

/* ========================= 内部过程变量 ========================= */

static bsp_adc_scan_adc_t s_adc[BSP_ADC_SCAN_MAX_ADC] = {0};
static uint8_t s_initialized = 0U;

/**
  * @brief  初始化 ADC 采集层
  * @retval bsp_adc_scan_status_t  见 bsp_adc_scan_status_t 定义
  */
bsp_adc_scan_status_t bsp_adc_scan_init(void)
{
  uint8_t i;

  for (i = 0U; i < BSP_ADC_SCAN_MAX_ADC; i++)
  {
    if (s_adc_cfg[i].active != 0U)
    {
      s_adc[i].handle        = s_adc_cfg[i].handle;
      s_adc[i].channel_count = s_adc_cfg[i].channel_count;
      s_adc[i].active        = 1U;

      if (HAL_ADC_Start_DMA(s_adc[i].handle,
                            (uint32_t *)s_adc[i].raw,
                            s_adc[i].channel_count) != HAL_OK)
      {
        return BSP_ADC_SCAN_ERR_ADC;
      }
    }
  }

  s_initialized = 1U;
  return BSP_ADC_SCAN_OK;
}

/**
  * @brief  读取指定 ADC 指定通道的最新原始采样值（非阻塞）
  * @param  adc_id   ADC 序号
  * @param  channel  通道下标
  * @param  value    输出参数：原始 ADC 值
  * @retval bsp_adc_scan_status_t  见 bsp_adc_scan_status_t 定义
  */
bsp_adc_scan_status_t bsp_adc_scan_get_raw(uint8_t adc_id, uint8_t channel,
                                           bsp_adc_scan_raw_t *value)
{
  if (s_initialized == 0U)
  {
    return BSP_ADC_SCAN_ERR_NOT_INIT;
  }
  if (value == NULL)
  {
    return BSP_ADC_SCAN_ERR_PARAM;
  }
  if (adc_id >= BSP_ADC_SCAN_MAX_ADC)
  {
    return BSP_ADC_SCAN_ERR_PARAM;
  }
  if (s_adc[adc_id].active == 0U)
  {
    return BSP_ADC_SCAN_ERR_PARAM;
  }
  if (channel >= s_adc[adc_id].channel_count)
  {
    return BSP_ADC_SCAN_ERR_PARAM;
  }

  *value = s_adc[adc_id].raw[channel];
  return BSP_ADC_SCAN_OK;
}
