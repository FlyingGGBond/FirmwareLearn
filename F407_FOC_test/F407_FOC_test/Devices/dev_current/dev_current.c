/**
  ******************************************************************************
  * @file    dev_current.c
  * @brief   电流采集模块实现（设备驱动层）
  ******************************************************************************
  */
#include "dev_current.h"
#include "bsp_adc_scan.h"

/* ========================= 内部类型 ========================= */

/**
  * @brief 单路电流实例的内部过程变量（零点、滤波状态）
  */
typedef struct
{
  bsp_adc_scan_raw_t zero_raw;    /* 0A 时电流通道原始值（零点标定结果） */
  float filter_prev;              /* 一阶低通滤波器上一拍输出 */
  uint8_t initialized;            /* 该实例是否已初始化 */
} dev_current_internal_t;

/**
  * @brief 单路电流实例的接线配置
  */
typedef struct
{
  uint8_t adc_id;          /* 所用 ADC 序号（对应 bsp_adc_scan 配置表，0 = ADC1） */
  uint8_t channel_index;   /* 电流通道在 DMA 缓冲中的下标 */
  uint8_t active;          /* 是否启用该路 */
} dev_current_cfg_t;

/* ========================= 配置表（按需修改） ========================= */

/**
  * @brief 每路 INA240 的接线配置
  * @note  新增电流采样时，把对应项 active 置 1 并填好 adc_id/channel_index。
  *        未接传感器的路保持 active = 0，init/loop 会自动跳过。
  */
static const dev_current_cfg_t s_current_cfg[DEV_CURRENT_INSTANCE_MAX] =
{
  { .adc_id = 0U, .channel_index = 0U, .active = 1U },  /* 电流0：ADC1 dma[0] */
  { .adc_id = 0U, .channel_index = 1U, .active = 1U },  /* 电流1：ADC1 dma[1] */
  { .adc_id = 0U, .channel_index = 2U, .active = 1U },   /* 电流2：ADC2 dma[0] */
  { .adc_id = 0U, .channel_index = 3U, .active = 1U }   /* 电流3：ADC3 dma[0] */
};

/* ========================= 内部过程变量 ========================= */

static dev_current_internal_t s_current_state[DEV_CURRENT_INSTANCE_MAX] = {0};

/* 共享实际 VDDA：由 VREFINT 反推，供所有电流通道的电压换算统一校准 */
static float s_vdda = DEV_CURRENT_VDDA_DEFAULT_V;

/* 对外数据结构体定义 */
dev_current_data_t dev_current_data[DEV_CURRENT_INSTANCE_MAX] = {0};

/* ========================= 内部函数 ========================= */

/**
  * @brief  单独采集 VREFINT，反推并更新共享 VDDA
  * @note   所有电流通道共用同一个 VDDA，只需在循环开始采一次。
  *         关闭 VREFINT 校正（DEV_CURRENT_VREFINT_ENABLE = 0）时使用默认 VDDA。
  */
static void dev_current_update_vdda(void)
{
  bsp_adc_scan_raw_t vrefint_raw = 0U;
  uint16_t vrefint_cal;

  if (DEV_CURRENT_VREFINT_ENABLE == 0U)
  {
    s_vdda = DEV_CURRENT_VDDA_DEFAULT_V;
    return;
  }

  if (bsp_adc_scan_get_raw(DEV_CURRENT_VREFINT_ADC_ID,
                           DEV_CURRENT_VREFINT_CHANNEL_INDEX,
                           &vrefint_raw) != BSP_ADC_SCAN_OK)
  {
    return;   /* 读取失败，保持上次 VDDA */
  }

  if (vrefint_raw == 0U)
  {
    return;   /* 防除零 */
  }

  vrefint_cal = *DEV_CURRENT_VREFINT_CAL_ADDR;
  s_vdda = (DEV_CURRENT_VDDA_CAL_MV / 1000.0f)
           * (float)vrefint_cal / (float)vrefint_raw;
}

/* ========================= 对外接口 ========================= */

/**
  * @brief  初始化电流采集模块
  * @retval dev_current_status_t  见 dev_current_status_t 定义
  */
dev_current_status_t dev_current_init(void)
{
  uint32_t i;

  /* 等待 ADC 采集层 DMA 完成首轮转换（仅初始化时的一次性延时） */
  HAL_Delay(10);

  s_vdda = DEV_CURRENT_VDDA_DEFAULT_V;   /* 初始化共享 VDDA */

  for (i = 0U; i < DEV_CURRENT_INSTANCE_MAX; i++)
  {
    uint32_t sum = 0U;
    uint32_t n;
    bsp_adc_scan_raw_t raw = 0U;

    if (s_current_cfg[i].active == 0U)
    {
      continue;   /* 未启用的路跳过，不做标定 */
    }

    /* 零点标定：电流为 0A 时多次采样求平均 */
    for (n = 0U; n < DEV_CURRENT_ZERO_CAL_SAMPLES; n++)
    {
      if (bsp_adc_scan_get_raw(s_current_cfg[i].adc_id,
                               s_current_cfg[i].channel_index, &raw) != BSP_ADC_SCAN_OK)
      {
        return DEV_CURRENT_ERR_ADC;
      }
      sum += raw;
      HAL_Delay(1);
    }
    s_current_state[i].zero_raw = (bsp_adc_scan_raw_t)(sum / DEV_CURRENT_ZERO_CAL_SAMPLES);

    s_current_state[i].filter_prev = 0.0f;
    s_current_state[i].initialized = 1U;
  }

  return DEV_CURRENT_OK;
}

/**
  * @brief  电流采集循环处理（非阻塞）
  * @retval dev_current_status_t  见 dev_current_status_t 定义
  */
#define DEV_CURRENT_LOOP_TIME_MS (10U)
static uint32_t s_loop_time = 0U;
dev_current_status_t dev_current_loop(void)
{
  // 限制循环频率，避免过快读取 ADC 数据
  if(HAL_GetTick() - s_loop_time < DEV_CURRENT_LOOP_TIME_MS)
  {
    return DEV_CURRENT_OK;
  }
  s_loop_time = HAL_GetTick();
  uint32_t i;

  /* 先单独采集 VREFINT，更新共享 VDDA，用于本周期所有通道的电压换算校准 */
  dev_current_update_vdda();

  for (i = 0U; i < DEV_CURRENT_INSTANCE_MAX; i++)
  {
    bsp_adc_scan_raw_t raw;
    float vout;
    float vzero;
    float current;

    if (s_current_state[i].initialized == 0U)
    {
      continue;   /* 未启用的路跳过 */
    }

    /* 读取电流通道原始值 */
    if (bsp_adc_scan_get_raw(s_current_cfg[i].adc_id,
                             s_current_cfg[i].channel_index, &raw) != BSP_ADC_SCAN_OK)
    {
      return DEV_CURRENT_ERR_ADC;
    }

    /* 原始值 -> 电压（以共享 VDDA 作为 ADC 参考，统一校准） */
    vout  = (float)raw * s_vdda / DEV_CURRENT_ADC_FULL_SCALE;
    vzero = (float)s_current_state[i].zero_raw * s_vdda / DEV_CURRENT_ADC_FULL_SCALE;

    /* 电压差 -> 电流（双向，可正可负） */
    current = (vout - vzero) / DEV_CURRENT_SENSITIVITY_V_PER_A;

    /* 一阶低通滤波 */
    s_current_state[i].filter_prev = DEV_CURRENT_FILTER_ALPHA * current
                                     + (1.0f - DEV_CURRENT_FILTER_ALPHA) * s_current_state[i].filter_prev;

    /* 刷新对外数据结构体 */
    dev_current_data[i].raw              = raw;
    dev_current_data[i].voltage          = vout;
    dev_current_data[i].current          = current;
    dev_current_data[i].current_filtered = s_current_state[i].filter_prev;
  }

  return DEV_CURRENT_OK;
}
