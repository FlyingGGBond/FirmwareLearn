#include "as5600.h"

#include "time.h"

static uint32_t read_time_ms = 0;

static float as5600_test[10] = {0};

/************************ 全局变量定义 ************************/
AS5600_IIC_TypeDef as5600_iic = {0};
AS5600_TypeDef as5600 = {0};

uint8_t as5600_CalcData(AS5600_TypeDef* as5600);

void as5600_Init(void) {
  // 绑定I2C句柄
  as5600_iic.hi2c = &hi2c1;
  as5600.iic = &as5600_iic;

  // time_init();
}

void as5600_Loop(void) {
  as5600_test[0] = HAL_GetTick();
  if (HAL_GetTick() - read_time_ms >= 1) {
    read_time_ms = HAL_GetTick();
    as5600_iic_read_angle(as5600.iic);
  }
  as5600_iic_loop_process(as5600.iic);
  as5600_CalcData(&as5600);
}

/**
 * @brief  I2C接收完成回调处理
 * @param  hi2c: 触发中断的I2C句柄
 */
void HAL_I2C_MemRxCpltCallback(I2C_HandleTypeDef* hi2c) {
  if (hi2c == as5600_iic.hi2c) {
    as5600_I2C_RxCpltCallback(as5600.iic);
  }
}

void HAL_I2C_ErrorCallback(I2C_HandleTypeDef* hi2c) {
  if (hi2c == as5600_iic.hi2c) {
    // 清除HAL错误标志，重置自定义状态
    HAL_I2C_DeInit(hi2c);
    HAL_I2C_Init(hi2c);
    as5600_iic.state = AS5600_STATE_IDLE;
    as5600_iic.flag.rx_done_flag = 0;
    as5600_iic.flag.read_done_flag = 0;
  }
}

/**
 * @brief  根据原始角度，计算角度、角速度、转速
 * @param  as5600: AS5600实例指针
 * @retval
 */
uint8_t as5600_CalcData(AS5600_TypeDef* as5600) {
  if (as5600 == NULL) {
    return 0;
  }
  if (as5600->iic->flag.read_done_flag == 0) {
    return 2;
  }
  as5600->iic->flag.read_done_flag = 0;
  // 原始值转为角度(0~360°)
  float angle_deg_now =
      (float)as5600->iic->data.angle_raw * 360.0f / AS5600_RESOLUTION;

  angle_process_deg(&as5600->data, angle_deg_now);
  return 1;
}
