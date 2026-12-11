#include "as5600_iic.h"
uint32_t as5600_statetime = 0;

uint8_t as5600_iic_read_angle(AS5600_IIC_TypeDef* as5600iic) {
  if (HAL_GetTick() - as5600_statetime > 100) {
    HAL_I2C_DeInit(as5600iic->hi2c);
    HAL_I2C_Init(as5600iic->hi2c);
    as5600_statetime = HAL_GetTick();
    as5600iic->state = AS5600_STATE_IDLE;
  }
  if (as5600iic->state != AS5600_STATE_IDLE) {
    return 2;
  }
  as5600_statetime = HAL_GetTick();
  as5600iic->state = AS5600_STATE_READ;
  HAL_StatusTypeDef status = HAL_I2C_Mem_Read_IT(
      as5600iic->hi2c, AS5600_DEV_ADDR, AS5600_REG_RAW_ANGLE,
      I2C_MEMADD_SIZE_8BIT, as5600iic->data.rx_buf, 2);
  if (status != HAL_OK) {
    return 1;
  } else {
    return 0;
  }
}

void as5600_iic_loop_process(AS5600_IIC_TypeDef* as5600iic) {
  if (as5600iic->flag.rx_done_flag == 1) {
    as5600iic->flag.rx_done_flag = 0;
    // 解析12位原始角度值(大端模式,高字节在前)
    as5600iic->data.angle_raw = ((uint16_t)(as5600iic->data.rx_buf[0] << 8) |
                                 as5600iic->data.rx_buf[1]) &
                                0x0FFF;

    as5600iic->flag.read_done_flag = 1;
    as5600iic->state = AS5600_STATE_IDLE;
  }
}

void as5600_I2C_RxCpltCallback(AS5600_IIC_TypeDef* as5600iic) {
  as5600iic->flag.rx_done_flag = 1;
}
