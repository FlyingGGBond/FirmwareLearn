/**
  ******************************************************************************
  * @file    dev_as5600.c
  * @brief   AS5600 磁编码器器件驱动实现
  ******************************************************************************
  */
#include "dev_as5600.h"
#include "bsp_time.h"

/* ========================= 内部过程变量 ========================= */

static uint8_t s_rx_buf[2];             /* I2C 接收缓冲（2 字节原始角度） */
static uint16_t s_interval_us = DEV_AS5600_INTERVAL_US;
static uint16_t s_last_start_us = 0U;   /* 上次发起读取时刻 */
static uint8_t s_busy = 0U;             /* 读取进行中 */
static uint8_t s_rx_done = 0U;          /* 本周期读取完成（回调置位） */
static uint8_t s_initialized = 0U;

/* 对外数据实例 */
dev_as5600_data_t dev_as5600_data = {0};

/* ========================= 内部函数 ========================= */

/**
  * @brief  I2C 读取完成回调（在 bsp_i2c 循环内被调用）
  * @param  user   未使用
  * @param  status 读取结果
  */
static void dev_as5600_on_rx_done(void *user, bsp_i2c_status_t status)
{
  (void)user;
  s_busy = 0U;
  if (status == BSP_I2C_OK)
  {
    s_rx_done = 1U;
  }
}

/* ========================= 对外接口 ========================= */

dev_as5600_status_t dev_as5600_init(void)
{
  alg_angle_init(&dev_as5600_data.angle);
  s_interval_us = DEV_AS5600_INTERVAL_US;
  s_last_start_us = (uint16_t)bsp_time_get_us();
  s_busy = 0U;
  s_rx_done = 0U;
  s_initialized = 1U;
  return DEV_AS5600_OK;
}

dev_as5600_status_t dev_as5600_set_interval_us(uint16_t us)
{
  if (us == 0U || us > DEV_AS5600_INTERVAL_MAX_US)
  {
    return DEV_AS5600_ERR_PARAM;
  }
  s_interval_us = us;
  return DEV_AS5600_OK;
}

dev_as5600_status_t dev_as5600_loop(void)
{
  uint16_t now;
  uint16_t elapsed;
  bsp_i2c_req_t req;

  if (s_initialized == 0U)
  {
    return DEV_AS5600_ERR_NOT_INIT;
  }

  dev_as5600_data.data_updated = 0U;

  /* 解析完成数据 */
  if (s_rx_done != 0U)
  {
    uint16_t raw;

    s_rx_done = 0U;
    raw = ((uint16_t)s_rx_buf[0] << 8) | (uint16_t)s_rx_buf[1];
    dev_as5600_data.raw = raw & 0x0FFFU;
    dev_as5600_data.angle_deg =
        (float)dev_as5600_data.raw * 360.0f / (float)DEV_AS5600_RESOLUTION;

    alg_angle_update(&dev_as5600_data.angle, dev_as5600_data.angle_deg,
                     (uint16_t)bsp_time_get_us());
    dev_as5600_data.data_updated = 1U;
  }

  /* 按设定频率发起读取 */
  if (s_busy == 0U)
  {
    now = (uint16_t)bsp_time_get_us();
    elapsed = (uint16_t)(now - s_last_start_us);
    if (elapsed >= s_interval_us)
    {
      req.dev_addr = DEV_AS5600_DEV_ADDR;
      req.mem_addr = DEV_AS5600_REG_RAW_ANGLE;
      req.mem_addr_size = I2C_MEMADD_SIZE_8BIT;
      req.buf = s_rx_buf;
      req.len = 2U;
      req.timeout_us = 0U;   /* 0 = 使用 bsp_i2c 通道默认超时 */

      if (bsp_i2c_mem_read(DEV_AS5600_CHANNEL, &req,
                                dev_as5600_on_rx_done, NULL) == BSP_I2C_OK)
      {
        s_busy = 1U;
        s_last_start_us = now;
      }
    }
  }

  return DEV_AS5600_OK;
}
