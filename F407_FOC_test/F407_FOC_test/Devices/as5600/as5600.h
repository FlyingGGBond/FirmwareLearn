#ifndef __AS5600_H__
#define __AS5600_H__

#include "angle_calculate.h"
#include "as5600_iic.h"

#define AS5600_RESOLUTION 4096  // 12位ADC分辨率

typedef struct {
  AS5600_IIC_TypeDef* iic;
  Angle_DataTypeDef data;
} AS5600_TypeDef;

void as5600_Init(void);
void as5600_Loop(void);

extern AS5600_TypeDef as5600;

#endif /* __AS5600_H__ */
