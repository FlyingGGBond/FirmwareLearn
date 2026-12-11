/**
  ******************************************************************************
  * @file    dev_as5600.h
  * @brief   AS5600 磁编码器器件驱动（设备驱动层）
  *
  *  基于 bsp_i2c 非阻塞读取 AS5600 原始角度寄存器，换算为角度（度），
  *  并交给 alg_angle 做滤波、速度与单位换算。支持设定读取频率（us）。
  ******************************************************************************
  */
#ifndef __DEV_AS5600_H__
#define __DEV_AS5600_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"
#include "bsp_i2c.h"
#include "alg_angle.h"

/* ============================ 配置宏（按需修改） ============================ */

/* AS5600 7 位从机地址（ADDR 接地），HAL 需左移 1 位 */
#define DEV_AS5600_DEV_ADDR       (0x36U << 1)

/* 原始角度寄存器地址（12bit，2 字节，大端） */
#define DEV_AS5600_REG_RAW_ANGLE  (0x0CU)

/* 12 位分辨率 */
#define DEV_AS5600_RESOLUTION     (4096U)

/* 所用 I2C 通道（对应 bsp_i2c 配置表） */
#define DEV_AS5600_CHANNEL        BSP_I2C_CH1

/* 默认读取间隔（us），1ms */
#define DEV_AS5600_INTERVAL_US    (1000U)

/* 读取间隔上限：bsp_time 为 16bit us 计数，回绕周期 65.536ms */
#define DEV_AS5600_INTERVAL_MAX_US (65535U)

/* ============================ 类型定义 ============================ */

/**
  * @brief AS5600 驱动操作结果（函数返回值）
  */
typedef enum
{
  DEV_AS5600_OK = 0,         /* 操作成功 */
  DEV_AS5600_ERR_NOT_INIT,   /* 未初始化 */
  DEV_AS5600_ERR_PARAM       /* 参数非法 */
} dev_as5600_status_t;

/**
  * @brief AS5600 对外数据（全局，便于调试观察）
  */
typedef struct
{
  uint16_t raw;               /* 原始角度寄存器值（0~4095） */
  float angle_deg;            /* 原始角度（度，滤波前） */
  alg_angle_t angle;          /* 角度处理结果（滤波角度/速度/圈数/换算） */
  uint8_t data_updated;       /* 本周期是否产生新角度（loop 内有效） */
} dev_as5600_data_t;

/* 全局数据实例，供调试与上层读取 */
extern dev_as5600_data_t dev_as5600_data;

/* ============================ 对外接口 ============================ */

/**
  * @brief  初始化 AS5600 驱动（复位数据与读取间隔）
  * @retval dev_as5600_status_t  见 dev_as5600_status_t
  */
dev_as5600_status_t dev_as5600_init(void);

/**
  * @brief  AS5600 循环处理（非阻塞，需在主循环周期调用）
  * @note   内部按设定频率发起读取，并解析完成数据
  * @retval dev_as5600_status_t  见 dev_as5600_status_t
  */
dev_as5600_status_t dev_as5600_loop(void);

/**
  * @brief  设置数据读取频率
  * @param  us  读取间隔，单位 us（须 1 ~ 65535）
  * @retval dev_as5600_status_t  见 dev_as5600_status_t
  */
dev_as5600_status_t dev_as5600_set_interval_us(uint16_t us);

#ifdef __cplusplus
}
#endif

#endif /* __DEV_AS5600_H__ */
