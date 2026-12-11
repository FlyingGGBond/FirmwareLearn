/**
  ******************************************************************************
  * @file    bsp_i2c.c
  * @brief   I2C 外设驱动实现（BSP 板级支持包）
  ******************************************************************************
  */
#include "bsp_i2c.h"
#include "i2c.h"

/* ========================= 配置宏 ========================= */

/* 总线恢复时钟半周期（us） */
#define BSP_I2C_RECOVER_CLK_US   (10U)

/* 总线恢复最大时钟脉冲数（一个字节 + ACK 共 9 个） */
#define BSP_I2C_RECOVER_MAX_CLK  (9U)

/* ========================= 内部类型 ========================= */

/**
  * @brief I2C 操作类型
  */
typedef enum
{
  BSP_I2C_OP_NONE = 0,     /* 无操作 */
  BSP_I2C_OP_MEM_READ,     /* 寄存器读 */
  BSP_I2C_OP_MEM_WRITE     /* 寄存器写 */
} bsp_i2c_op_t;

/**
  * @brief 单通道实例配置
  */
typedef struct
{
  I2C_HandleTypeDef *hi2c;   /* 绑定的 HAL 句柄 */
  uint32_t timeout_us;       /* 默认超时 */
  GPIO_TypeDef *scl_port;    /* SCL GPIO 端口 */
  uint16_t scl_pin;          /* SCL 引脚 */
  GPIO_TypeDef *sda_port;    /* SDA GPIO 端口 */
  uint16_t sda_pin;          /* SDA 引脚 */
} bsp_i2c_cfg_t;

/**
  * @brief I2C 总线实例上下文（内部）
  */
typedef struct
{
  I2C_HandleTypeDef *hi2c;         /* HAL 句柄 */
  const bsp_i2c_cfg_t *cfg;        /* 所属配置（含 SCL/SDA 引脚） */
  bsp_i2c_state_t state;           /* 运行状态 */
  bsp_i2c_op_t op;                 /* 当前操作类型 */
  bsp_i2c_req_t req;               /* 当前事务请求 */
  uint16_t start_us;               /* 事务起始时刻（us 计数） */
  uint32_t retry_count;            /* 已重试次数 */
  uint8_t init_done;               /* 是否已初始化 */
  volatile uint8_t cplt_flag;      /* 完成标志（中断置位） */
  volatile uint8_t err_flag;       /* 错误标志（中断置位） */
  volatile uint32_t err_code;      /* HAL 错误码（中断写入） */
  bsp_i2c_done_cb_t done_cb;       /* 完成回调 */
  void *user;                      /* 回调用户参数 */
} bsp_i2c_bus_t;


/* ========================= 配置表（移植时按需修改） ========================= */

/**
  * @brief 通道实例映射表
  * @note  新增 I2C 通道时，扩展 BSP_I2C_CHANNEL_MAX 并在此追加一项即可。
  */
static const bsp_i2c_cfg_t s_cfg[BSP_I2C_CHANNEL_MAX] =
{
  /* CH1 -> I2C1（PB6=SCL, PB7=SDA） */
  { &hi2c1, BSP_I2C_TIMEOUT_US, GPIOB, GPIO_PIN_6, GPIOB, GPIO_PIN_7 }
};

/* ========================= 内部过程变量 ========================= */

static bsp_i2c_bus_t s_bus[BSP_I2C_CHANNEL_MAX] = {0};
static bsp_i2c_bus_t *s_bus_reg[BSP_I2C_CHANNEL_MAX];  /* 中断回调按 hi2c 反查实例 */
static uint8_t s_bus_count = 0U;
static uint8_t s_initialized = 0U;

/* ========================= 内部函数 ========================= */

/**
  * @brief  根据 HAL 句柄查找对应总线实例
  * @param  hi2c  HAL 句柄
  * @retval 命中返回实例指针，否则返回 NULL
  */
static bsp_i2c_bus_t *bsp_i2c_find(I2C_HandleTypeDef *hi2c)
{
  uint8_t i;
  for (i = 0U; i < s_bus_count; i++)
  {
    if (s_bus_reg[i]->hi2c == hi2c)
    {
      return s_bus_reg[i];
    }
  }
  return NULL;
}

/**
  * @brief  启动一次 I2C 中断事务
  * @param  bus  实例上下文指针
  * @retval HAL_StatusTypeDef  HAL 启动结果
  */
static HAL_StatusTypeDef bsp_i2c_launch(bsp_i2c_bus_t *bus)
{
  if (bus->op == BSP_I2C_OP_MEM_READ)
  {
    return HAL_I2C_Mem_Read_IT(bus->hi2c, bus->req.dev_addr, bus->req.mem_addr,
                               bus->req.mem_addr_size, bus->req.buf, bus->req.len);
  }
  if (bus->op == BSP_I2C_OP_MEM_WRITE)
  {
    return HAL_I2C_Mem_Write_IT(bus->hi2c, bus->req.dev_addr, bus->req.mem_addr,
                                bus->req.mem_addr_size, bus->req.buf, bus->req.len);
  }
  return HAL_ERROR;
}

/**
  * @brief  忙等微秒延时（仅用于总线恢复的极短延时，非业务阻塞逻辑）
  * @param  us  延时时长（us）
  */
static void bsp_i2c_delay_us(uint16_t us)
{
  uint16_t start = (uint16_t)BSP_I2C_GET_US();
  while ((uint16_t)((uint16_t)BSP_I2C_GET_US() - start) < us)
  {
  }
}

/**
  * @brief  硬件解锁 I2C 总线（释放被从机拉低的 SDA）并复位外设
  * @param  cfg  通道配置（含 SCL/SDA 引脚）
  * @note  主机中途停止时钟时，从机可能一直拉低 SDA，仅 DeInit/Init 无法释放；
  *        需手动翻转 SCL 产生时钟脉冲，让从机完成当前传输并释放 SDA。
  */
static void bsp_i2c_bus_recover(const bsp_i2c_cfg_t *cfg)
{
  GPIO_InitTypeDef gpio = {0};
  uint8_t i;

  HAL_I2C_DeInit(cfg->hi2c);

  /* SCL、SDA 均配为开漏输出（I2C 开漏，拉高靠外部上拉） */
  gpio.Mode = GPIO_MODE_OUTPUT_OD;
  gpio.Pull = GPIO_PULLUP;
  gpio.Speed = GPIO_SPEED_FREQ_HIGH;
  gpio.Pin = cfg->scl_pin;
  HAL_GPIO_Init(cfg->scl_port, &gpio);
  gpio.Pin = cfg->sda_pin;
  HAL_GPIO_Init(cfg->sda_port, &gpio);

  /* 先释放两条线（ODR=1 => 开漏高阻，靠上拉拉高） */
  HAL_GPIO_WritePin(cfg->scl_port, cfg->scl_pin, GPIO_PIN_SET);
  HAL_GPIO_WritePin(cfg->sda_port, cfg->sda_pin, GPIO_PIN_SET);

  /* 若 SDA 被从机拉低，翻转 SCL 直到其释放（最多 N 个时钟） */
  for (i = 0U; i < BSP_I2C_RECOVER_MAX_CLK; i++)
  {
    if (HAL_GPIO_ReadPin(cfg->sda_port, cfg->sda_pin) == GPIO_PIN_SET)
    {
      break;   /* SDA 已释放 */
    }
    HAL_GPIO_WritePin(cfg->scl_port, cfg->scl_pin, GPIO_PIN_RESET);
    bsp_i2c_delay_us(BSP_I2C_RECOVER_CLK_US);
    HAL_GPIO_WritePin(cfg->scl_port, cfg->scl_pin, GPIO_PIN_SET);
    bsp_i2c_delay_us(BSP_I2C_RECOVER_CLK_US);
  }

  /* 产生 STOP 条件（SCL=1 期间 SDA 0->1），让从机退出挂起并复位到空闲 */
  // HAL_GPIO_WritePin(cfg->scl_port, cfg->scl_pin, GPIO_PIN_RESET);
  // bsp_i2c_delay_us(BSP_I2C_RECOVER_CLK_US);
  // HAL_GPIO_WritePin(cfg->sda_port, cfg->sda_pin, GPIO_PIN_RESET);   /* SDA=0 */
  // bsp_i2c_delay_us(BSP_I2C_RECOVER_CLK_US);
  // HAL_GPIO_WritePin(cfg->scl_port, cfg->scl_pin, GPIO_PIN_SET);     /* SCL=1 */
  // bsp_i2c_delay_us(BSP_I2C_RECOVER_CLK_US);
  HAL_GPIO_WritePin(cfg->sda_port, cfg->sda_pin, GPIO_PIN_SET);     /* SDA 0->1 = STOP */
  bsp_i2c_delay_us(BSP_I2C_RECOVER_CLK_US);
  /* 恢复 I2C 复用（MspInit 会重新配置 GPIO 与中断） */
  //HAL_I2C_Init(cfg->hi2c);
  MX_I2C1_Init();
}

/**
  * @brief  复位总线并自动重试
  * @param  bus        实例上下文指针
  * @param  is_timeout 本次失败原因是否为超时（1=超时，0=总线错误）
  * @retval bsp_i2c_status_t  见 bsp_i2c_status_t
  */
static bsp_i2c_status_t bsp_i2c_recover(bsp_i2c_bus_t *bus, uint8_t is_timeout)
{
  /* 硬件解锁总线并复位外设 */
  bsp_i2c_bus_recover(bus->cfg);

  if (bus->retry_count < BSP_I2C_MAX_RETRY)
  {
    bus->retry_count++;
    bus->cplt_flag = 0U;
    bus->err_flag = 0U;
    bus->err_code = 0U;

    if (bsp_i2c_launch(bus) != HAL_OK)
    {
      bus->state = BSP_I2C_STATE_IDLE;
      bus->op = BSP_I2C_OP_NONE;
      if (bus->done_cb != NULL)
      {
        bus->done_cb(bus->user, BSP_I2C_ERR_FAIL);
      }
      return BSP_I2C_ERR_FAIL;
    }
    bus->start_us = (uint16_t)BSP_I2C_GET_US();
    return BSP_I2C_OK;   /* 重试事务进行中 */
  }

  /* 重试耗尽，最终失败 */
  {
    bsp_i2c_status_t status = (is_timeout != 0U) ? BSP_I2C_ERR_TIMEOUT : BSP_I2C_ERR_FAIL;
    bus->state = BSP_I2C_STATE_IDLE;
    bus->op = BSP_I2C_OP_NONE;
    if (bus->done_cb != NULL)
    {
      bus->done_cb(bus->user, status);
    }
    return status;
  }
}

/**
  * @brief  发起一次事务（内部通用入口）
  * @param  bus  实例上下文指针
  * @param  op   操作类型
  * @param  req  事务请求
  * @param  cb   完成回调
  * @param  user 回调用户参数
  * @retval bsp_i2c_status_t  见 bsp_i2c_status_t
  */
static bsp_i2c_status_t bsp_i2c_start(bsp_i2c_bus_t *bus, bsp_i2c_op_t op,
                                      const bsp_i2c_req_t *req,
                                      bsp_i2c_done_cb_t cb, void *user)
{
  HAL_StatusTypeDef hal_status;

  if (bus == NULL || req == NULL || req->buf == NULL || req->len == 0U)
  {
    return BSP_I2C_ERR_PARAM;
  }
  if (req->timeout_us > BSP_I2C_TIMEOUT_MAX_US)
  {
    return BSP_I2C_ERR_PARAM;
  }
  if (bus->init_done == 0U)
  {
    return BSP_I2C_ERR_NOT_INIT;
  }
  if (bus->state != BSP_I2C_STATE_IDLE)
  {
    return BSP_I2C_ERR_BUSY;
  }

  bus->req = *req;
  bus->op = op;
  bus->done_cb = cb;
  bus->user = user;
  bus->retry_count = 0U;
  bus->cplt_flag = 0U;
  bus->err_flag = 0U;
  bus->err_code = 0U;

  hal_status = bsp_i2c_launch(bus);
  if (hal_status == HAL_BUSY)
  {
    /* HAL 句柄卡在非 READY（上次异常传输残留，如 SCL 断开后恢复不及时），
       复位外设恢复句柄为 READY 后再重试一次 */
    bsp_i2c_bus_recover(bus->cfg);
    hal_status = bsp_i2c_launch(bus);
  }

  if (hal_status != HAL_OK)
  {
    bus->op = BSP_I2C_OP_NONE;
    bus->state = BSP_I2C_STATE_IDLE;
    return (hal_status == HAL_BUSY) ? BSP_I2C_ERR_BUSY : BSP_I2C_ERR_HAL;
  }

  bus->state = BSP_I2C_STATE_BUSY;
  bus->start_us = (uint16_t)BSP_I2C_GET_US();
  return BSP_I2C_OK;
}

/**
  * @brief  驱动单个通道状态机（内部）
  * @param  bus  实例上下文指针
  * @retval bsp_i2c_status_t  见 bsp_i2c_status_t
  */
static bsp_i2c_status_t bsp_i2c_process(bsp_i2c_bus_t *bus)
{
  uint16_t now;
  uint16_t elapsed;

  if (bus == NULL)
  {
    return BSP_I2C_ERR_PARAM;
  }
  if (bus->init_done == 0U)
  {
    return BSP_I2C_ERR_NOT_INIT;
  }
  if (bus->state != BSP_I2C_STATE_BUSY)
  {
    return BSP_I2C_OK;   /* 空闲，无需处理 */
  }

  /* 完成 */
  if (bus->cplt_flag != 0U)
  {
    bus->cplt_flag = 0U;
    bus->state = BSP_I2C_STATE_IDLE;
    bus->op = BSP_I2C_OP_NONE;
    if (bus->done_cb != NULL)
    {
      bus->done_cb(bus->user, BSP_I2C_OK);
    }
    return BSP_I2C_OK;
  }

  /* 总线错误（中断回调置位） */
  if (bus->err_flag != 0U)
  {
    bus->err_flag = 0U;
    return bsp_i2c_recover(bus, 0U);
  }

  /* 超时判定（16bit 回绕安全的差值计算） */
  now = (uint16_t)BSP_I2C_GET_US();
  elapsed = (uint16_t)(now - bus->start_us);
  if (elapsed >= (uint16_t)bus->req.timeout_us)
  {
    return bsp_i2c_recover(bus, 1U);
  }

  return BSP_I2C_OK;   /* 传输仍在进行 */
}

/* ========================= 对外接口 ========================= */

bsp_i2c_status_t bsp_i2c_init(void)
{
  uint8_t i;

  s_bus_count = 0U;
  for (i = 0U; i < BSP_I2C_CHANNEL_MAX; i++)
  {
    if (s_cfg[i].hi2c == NULL)
    {
      continue;   /* 未配置的通道跳过 */
    }

    s_bus[i].hi2c = s_cfg[i].hi2c;
    s_bus[i].cfg = &s_cfg[i];
    s_bus[i].state = BSP_I2C_STATE_IDLE;
    s_bus[i].op = BSP_I2C_OP_NONE;
    s_bus[i].init_done = 1U;
    s_bus[i].cplt_flag = 0U;
    s_bus[i].err_flag = 0U;
    s_bus[i].err_code = 0U;
    s_bus[i].retry_count = 0U;
    s_bus[i].done_cb = NULL;
    s_bus[i].user = NULL;

    s_bus_reg[s_bus_count++] = &s_bus[i];
  }

  s_initialized = 1U;
  return BSP_I2C_OK;
}

bsp_i2c_status_t bsp_i2c_loop(void)
{
  uint8_t i;

  if (s_initialized == 0U)
  {
    return BSP_I2C_ERR_NOT_INIT;
  }

  for (i = 0U; i < s_bus_count; i++)
  {
    (void)bsp_i2c_process(s_bus_reg[i]);
  }

  return BSP_I2C_OK;
}

bsp_i2c_status_t bsp_i2c_mem_read(bsp_i2c_ch_t ch, const bsp_i2c_req_t *req,
                                  bsp_i2c_done_cb_t cb, void *user)
{
  bsp_i2c_req_t r;

  if (ch >= BSP_I2C_CHANNEL_MAX || req == NULL)
  {
    return BSP_I2C_ERR_PARAM;
  }
  if (s_initialized == 0U)
  {
    return BSP_I2C_ERR_NOT_INIT;
  }

  r = *req;
  if (r.timeout_us == 0U)
  {
    r.timeout_us = s_cfg[ch].timeout_us;
  }

  return bsp_i2c_start(&s_bus[ch], BSP_I2C_OP_MEM_READ, &r, cb, user);
}

bsp_i2c_status_t bsp_i2c_mem_write(bsp_i2c_ch_t ch, const bsp_i2c_req_t *req,
                                   bsp_i2c_done_cb_t cb, void *user)
{
  bsp_i2c_req_t r;

  if (ch >= BSP_I2C_CHANNEL_MAX || req == NULL)
  {
    return BSP_I2C_ERR_PARAM;
  }
  if (s_initialized == 0U)
  {
    return BSP_I2C_ERR_NOT_INIT;
  }

  r = *req;
  if (r.timeout_us == 0U)
  {
    r.timeout_us = s_cfg[ch].timeout_us;
  }

  return bsp_i2c_start(&s_bus[ch], BSP_I2C_OP_MEM_WRITE, &r, cb, user);
}

bsp_i2c_state_t bsp_i2c_get_state(bsp_i2c_ch_t ch)
{
  if (ch >= BSP_I2C_CHANNEL_MAX)
  {
    return BSP_I2C_STATE_IDLE;
  }
  return s_bus[ch].state;
}

/* ========================= HAL 中断回调（统一分发） ========================= */

/**
  * @brief 寄存器读完成回调（由 HAL 中断链调用）
  */
void HAL_I2C_MemRxCpltCallback(I2C_HandleTypeDef *hi2c)
{
  bsp_i2c_bus_t *bus = bsp_i2c_find(hi2c);
  if (bus != NULL && bus->op == BSP_I2C_OP_MEM_READ)
  {
    bus->cplt_flag = 1U;
  }
}

/**
  * @brief 寄存器写完成回调
  */
void HAL_I2C_MemTxCpltCallback(I2C_HandleTypeDef *hi2c)
{
  bsp_i2c_bus_t *bus = bsp_i2c_find(hi2c);
  if (bus != NULL && bus->op == BSP_I2C_OP_MEM_WRITE)
  {
    bus->cplt_flag = 1U;
  }
}

/**
  * @brief I2C 错误回调
  */
void HAL_I2C_ErrorCallback(I2C_HandleTypeDef *hi2c)
{
  bsp_i2c_bus_t *bus = bsp_i2c_find(hi2c);
  if (bus != NULL)
  {
    bus->err_code = hi2c->ErrorCode;
    bus->err_flag = 1U;
  }
}

/**
  * @brief I2C 中止完成回调
  */
void HAL_I2C_AbortCpltCallback(I2C_HandleTypeDef *hi2c)
{
  bsp_i2c_bus_t *bus = bsp_i2c_find(hi2c);
  if (bus != NULL)
  {
    bus->err_flag = 1U;
  }
}
