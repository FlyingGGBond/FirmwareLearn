#include "modbus.h"
#if defined MODBUS_MASTER
uint8_t modbus_flag = 0;
uint8_t modbus_id = 0x02;
uint16_t modbus_read_reg_num = 2;
uint16_t modbus_reg = 30000;
Modbus_FunctionCode_t modbus_mode = MODBUS_FC_READ_HOLDING_REGISTERS;

modbus_t modbus;

void HAL_UART_TxCpltCallback(UART_HandleTypeDef* huart) {
  if (huart == MODBUS_UART_HANDLE) {
    HAL_Modbus_TxCpltCallback(&modbus);
  }
}
void HAL_UART_RxCpltCallback(UART_HandleTypeDef* huart) {
  if (huart == MODBUS_UART_HANDLE) {
    HAL_Modbus_RxCpltCallback(&modbus);
  }
}

void Modbus_Init(void) {}
void Modbus_Loop(void) {
  if (modbus_flag > 0) {
    modbus_flag--;
    switch (modbus_mode) {
      case MODBUS_FC_READ_HOLDING_REGISTERS:
        Modbus_Read_Regs(&modbus, modbus_id, modbus_reg, modbus_read_reg_num);
        break;
      case MODBUS_FC_WRITE_SINGLE_REGISTER:
        Modbus_Write_Reg(&modbus, modbus_id, modbus_reg);
        break;
      case MODBUS_FC_WRITE_MULTIPLE_REGISTERS:
        Modbus_Write_Regs(&modbus, modbus_id, modbus_reg);
        break;
      default:
        break;
    }
  }
  Modbus_TxCplt_Process(&modbus);
  Modbus_RxCplt_Process(&modbus);
}
#endif

#if defined MODBUS_SLAVE
modbus_t modbus;

void HAL_UART_TxCpltCallback(UART_HandleTypeDef* huart) {
  if (huart == MODBUS_UART_HANDLE) {
    HAL_Modbus_TxCpltCallback(&modbus);
  }
}
void HAL_UART_RxCpltCallback(UART_HandleTypeDef* huart) {
  if (huart == MODBUS_UART_HANDLE) {
    HAL_Modbus_RxCpltCallback(&modbus);
  }
}

void Modbus_Init(void) { Modbus_Slave_Init(&modbus); }
void Modbus_Loop(void) {
  Modbus_TxCplt_Process(&modbus);
  Modbus_RxCplt_Process(&modbus);
}
#endif
