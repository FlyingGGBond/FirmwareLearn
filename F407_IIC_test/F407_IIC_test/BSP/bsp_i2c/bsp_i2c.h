/**
  ******************************************************************************
  * @file    bsp_i2c.h
  * @brief   I2C 外设驱动（BSP 板级支持包）
  *
  *  提供非阻塞的 I2C 寄存器读写。内部维护各通道（I2C1/I2C2...）状态机，
  *  对外仅暴露通道级读写接口与循环入口。HAL 句柄绑定与 us 级时间源在
  *  bsp_i2c.c 内部完成，移植时仅需修改配置表与 BSP_I2C_GET_US 宏。
  ******************************************************************************
  */
#ifndef __BSP_I2C_H__
#define __BSP_I2C_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"
#include "bsp_time.h"

/* ============================ 平台适配（移植时修改此处） ============================ */

/**
  * @brief 获取当前 us 级时间的宏
  * @note  移植到不同平台/时间源时，仅需修改此宏（及对应 include）。
  */
#define BSP_I2C_GET_US()   bsp_time_get_us()

/* ============================ 配置宏 ============================ */

/* I2C 通道实例数量（对应 bsp_i2c.c 内配置表项数） */
#define BSP_I2C_CHANNEL_MAX    (1U)

/* 单次事务超时/总线错误后的自动重试次数 */
#define BSP_I2C_MAX_RETRY      (3U)

/* 默认单次事务超时（us），须 <= 65535 */
#define BSP_I2C_TIMEOUT_US     (5000U)

/* 超时上限：TIM7 16bit 计数回绕周期为 65.536ms，故超时不得超过 65535us */
#define BSP_I2C_TIMEOUT_MAX_US (65535U)

/* ============================ 类型定义 ============================ */

/**
  * @brief I2C 操作结果（函数返回值）
  */
typedef enum
{
  BSP_I2C_OK = 0,          /* 操作成功 */
  BSP_I2C_ERR_NOT_INIT,    /* 模块/实例未初始化 */
  BSP_I2C_ERR_PARAM,       /* 参数非法 */
  BSP_I2C_ERR_BUSY,        /* 总线忙，事务进行中 */
  BSP_I2C_ERR_HAL,         /* HAL 启动事务失败 */
  BSP_I2C_ERR_TIMEOUT,     /* 事务超时 */
  BSP_I2C_ERR_FAIL         /* 事务最终失败（重试耗尽/总线错误） */
} bsp_i2c_status_t;

/**
  * @brief I2C 通道运行状态
  */
typedef enum
{
  BSP_I2C_STATE_IDLE = 0,  /* 空闲，可发起新事务 */
  BSP_I2C_STATE_BUSY       /* 事务进行中 */
} bsp_i2c_state_t;

/**
  * @brief I2C 通道枚举（对应 bsp_i2c.c 内配置表顺序）
  */
typedef enum
{
  BSP_I2C_CH1 = 0,         /* 通道 1：I2C1（PB6/PB7） */
  BSP_I2C_CHANNEL_COUNT
} bsp_i2c_ch_t;

/**
  * @brief I2C 事务请求描述（发起一次读/写所需参数）
  */
typedef struct
{
  uint16_t dev_addr;       /* 设备地址（7 位地址已左移 1 位） */
  uint16_t mem_addr;       /* 寄存器/内存地址 */
  uint16_t mem_addr_size;  /* 寄存器地址宽度：I2C_MEMADD_SIZE_8BIT/16BIT */
  uint8_t *buf;            /* 数据缓冲（读：接收；写：发送） */
  uint16_t len;            /* 数据长度（字节） */
  uint32_t timeout_us;     /* 单次事务超时（us，须 <= 65535）；0 = 用通道默认 */
} bsp_i2c_req_t;

/**
  * @brief 事务完成回调类型
  * @param user   发起时传入的用户参数
  * @param status 最终结果，见 bsp_i2c_status_t
  */
typedef void (*bsp_i2c_done_cb_t)(void *user, bsp_i2c_status_t status);

/* ============================ 对外接口 ============================ */

/**
  * @brief  初始化所有 I2C 通道（绑定 HAL 句柄）
  * @retval bsp_i2c_status_t  见 bsp_i2c_status_t
  */
bsp_i2c_status_t bsp_i2c_init(void);

/**
  * @brief  I2C 循环入口（非阻塞，需在业务主循环周期调用）
  * @note   内部逐个驱动各通道状态机
  * @retval bsp_i2c_status_t  见 bsp_i2c_status_t
  */
bsp_i2c_status_t bsp_i2c_loop(void);

/**
  * @brief  通过指定通道发起非阻塞寄存器读
  * @param  ch   通道，见 bsp_i2c_ch_t
  * @param  req  事务请求；timeout_us 为 0 时采用通道默认超时
  * @param  cb   完成回调（可为 NULL）
  * @param  user 回调用户参数
  * @retval bsp_i2c_status_t  见 bsp_i2c_status_t
  */
bsp_i2c_status_t bsp_i2c_mem_read(bsp_i2c_ch_t ch, const bsp_i2c_req_t *req,
                                  bsp_i2c_done_cb_t cb, void *user);

/**
  * @brief  通过指定通道发起非阻塞寄存器写
  * @param  ch   通道
  * @param  req  事务请求
  * @param  cb   完成回调（可为 NULL）
  * @param  user 回调用户参数
  * @retval bsp_i2c_status_t  见 bsp_i2c_status_t
  */
bsp_i2c_status_t bsp_i2c_mem_write(bsp_i2c_ch_t ch, const bsp_i2c_req_t *req,
                                   bsp_i2c_done_cb_t cb, void *user);

/**
  * @brief  查询指定通道运行状态
  * @param  ch  通道
  * @retval bsp_i2c_state_t  见 bsp_i2c_state_t
  */
bsp_i2c_state_t bsp_i2c_get_state(bsp_i2c_ch_t ch);

#ifdef __cplusplus
}
#endif

#endif /* __BSP_I2C_H__ */
