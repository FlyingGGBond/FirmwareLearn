#ifndef __AS5600_IIC_H__
#define __AS5600_IIC_H__

#include "i2c.h"

/************************ 硬件参数配置 ************************/
// AS5600 7位默认地址0x36(ADDR引脚接GND)，HAL库需左移1位
#define AS5600_DEV_ADDR (0x36 << 1)
// AS5600寄存器地址
#define AS5600_REG_RAW_ANGLE 0x0C  // 原始角度寄存器首地址(12位,2字节)
#define AS5600_REG_ANGLE     0x0E  // 校准后角度寄存器首地址(12位,2字节)
#define AS5600_REG_STATUS    0x0F  // 状态寄存器

/************************ 设备结构体 ************************/
typedef enum {
  AS5600_STATE_IDLE = 0x00,  // 空闲状态
  AS5600_STATE_READ,         // 读取状态

} AS5600_IIC_StateTypeDef;

typedef struct {
  uint8_t rx_done_flag;    // 接收完成标志位
  uint8_t read_done_flag;  // 读取完成标志位
} AS5600_IIC_FlagTypeDef;

typedef struct {
  uint16_t angle_raw;  // 原始角度值 0~4095
  uint8_t rx_buf[2];   // I2C接收数据缓冲区
} AS5600_IIC_DataTypeDef;

typedef struct {
  I2C_HandleTypeDef* hi2c;
  AS5600_IIC_StateTypeDef state;  // 设备状态
  AS5600_IIC_FlagTypeDef flag;    // 设备标志位
  AS5600_IIC_DataTypeDef data;    // 设备数据
} AS5600_IIC_TypeDef;

/************************ 全局变量与函数声明 ************************/

uint8_t as5600_iic_read_angle(AS5600_IIC_TypeDef* as5600iic);

void as5600_iic_loop_process(AS5600_IIC_TypeDef* as5600iic);

void as5600_I2C_RxCpltCallback(AS5600_IIC_TypeDef* as5600iic);

#endif /* __AS5600_IIC_H__ */
