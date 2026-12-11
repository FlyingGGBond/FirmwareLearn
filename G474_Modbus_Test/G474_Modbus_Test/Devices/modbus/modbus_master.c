#include "modbus_master.h"

#if defined(MODBUS_MASTER)

#include "string.h"

uint32_t modbus_test[10] = {0};

/**
 * @brief 发送完成回调函数,中断置标志位
 * @param modbus Modbus结构体指针
 */
void HAL_Modbus_TxCpltCallback(modbus_t* modbus) {
  modbus->tx.flag.start = 0;
  modbus->tx.flag.end = 1;
}

/**
 * @brief 接收完成回调函数,中断置标志位
 * @param modbus Modbus结构体指针
 */
void HAL_Modbus_RxCpltCallback(modbus_t* modbus) {
  modbus->rx.flag.start = 0;
  modbus->rx.flag.end = 1;
}

/**
 * @brief 发送数据
 * @param modbus Modbus结构体指针
 * @param data 数据缓冲区
 * @param len 数据字节长度
 */
void Modbus_Send(modbus_t* modbus, uint8_t* data, uint16_t len) {
  modbus->status = MODBUS_STATUS_SEND;
  // 重置标志位
  modbus->tx.flag.start = 0;
  modbus->tx.flag.end = 0;
  modbus->tx.flag.error = MODBUS_ERROR_NONE;
  modbus->tx.flag.success = 0;
  // 记录发送数据
  modbus->tx.target_data = data;
  modbus->tx.target_len = len;
  // 开启发送中断
  modbus->tx.starttime_ms = HAL_GetTick();
  HAL_GPIO_WritePin(RS485_EN_GPIO_Port, RS485_EN_Pin, MODBUS_DIR_SEND);
  HAL_StatusTypeDef status =
      HAL_UART_Transmit_IT(MODBUS_UART_HANDLE, data, len);
  if (status == HAL_OK) {
    modbus->tx.flag.start = 1;
  } else {
    modbus->tx.flag.error = MODBUS_ERROR_INTERRUPT;
  }
}

/**
 * @brief 接收数据
 * @param modbus Modbus结构体指针
 * @param len 数据字节长度
 */
void Modbus_Recv(modbus_t* modbus, uint8_t* data, uint16_t len) {
  modbus->status = MODBUS_STATUS_RECV;
  // 重置标志位
  modbus->rx.flag.start = 0;
  modbus->rx.flag.end = 0;
  modbus->rx.flag.error = MODBUS_ERROR_NONE;
  modbus->rx.flag.success = 0;
  // 开启接收中断
  modbus->rx.starttime_ms = HAL_GetTick();
  modbus->rx.target_data = data;
  modbus->rx.target_len = len;
  HAL_GPIO_WritePin(RS485_EN_GPIO_Port, RS485_EN_Pin, MODBUS_DIR_RECV);
  HAL_StatusTypeDef status = HAL_UART_Receive_IT(MODBUS_UART_HANDLE, data, len);
  if (status == HAL_OK) {
    modbus->rx.flag.start = 1;
  } else {
    modbus->rx.flag.error = MODBUS_ERROR_INTERRUPT;
  }
}

/**
 * @brief Modbus‑RTU CRC16
 * @param data 数据缓冲区
 * @param len 数据字节长度
 * @return 16位CRC值
 */
uint16_t Modbus_Crc16(const uint8_t* data, uint16_t len) {
  uint16_t crc = 0xFFFF;
  for (uint16_t i = 0; i < len; i++) {
    crc ^= data[i];
    for (uint8_t j = 0; j < 8; j++) {
      if (crc & 0x0001) {
        crc = (crc >> 1) ^ 0xA001;
      } else {
        crc >>= 1;
      }
    }
  }
  return crc;
}

/**
 * @brief 读取保持寄存器
 * @param modbus Modbus结构体指针
 * @param id 从站地址
 * @param address 寄存器地址
 * @param reg_num 寄存器数量,一个寄存器2字节
 * @note 此功能使用modbus->read_data和modbus->read_data_len读取数据
 */
void Modbus_Read_Regs(modbus_t* modbus, uint8_t id, uint16_t address,
                      uint16_t reg_num) {
  modbus->function_code = MODBUS_FC_READ_HOLDING_REGISTERS;
  // 编辑发送缓冲区
  modbus->tx.buffer[0] = id;
  modbus->tx.buffer[1] = MODBUS_FC_READ_HOLDING_REGISTERS;
  modbus->tx.buffer[2] = (address >> 8) & 0xFF;
  modbus->tx.buffer[3] = address & 0xFF;
  modbus->tx.buffer[4] = (reg_num >> 8) & 0xFF;
  modbus->tx.buffer[5] = reg_num & 0xFF;
  uint16_t crc = Modbus_Crc16(modbus->tx.buffer, 6);
  modbus->tx.buffer[6] = crc & 0xFF;  // 校验码低位在前
  modbus->tx.buffer[7] = (crc >> 8) & 0xFF;

  modbus->tx.target_len = 8;
  // 记录待接收数据长度，用于发送完成后开启接收中断
  // 应答长度为3（地址、功能、字节数）+数据量（寄存器数量*2）+2（CRC）
  modbus->rx.target_len = 3 + reg_num * 2 + 2;
  // 发送数据
  modbus->count = 1;  // 待执行任务数量
  Modbus_Send(modbus, modbus->tx.buffer, modbus->tx.target_len);
}

/**
 * @brief 写入保持寄存器
 * @param modbus Modbus结构体指针
 * @param id 从站地址
 * @param address 寄存器地址
 * @note 此函数使用modbus->write_data和modbus->write_data_len写入数据
 */
void Modbus_Write_Regs(modbus_t* modbus, uint8_t id, uint16_t address) {
  if (modbus->write_data_len >= 250) {
    modbus->rx.flag.error = MODBUS_ERROR_OTHER;
    return;
  }
  if (modbus->write_data_len % 2 != 0) {
    modbus->rx.flag.error = MODBUS_ERROR_OTHER;
    return;
  }
  modbus->function_code = MODBUS_FC_WRITE_MULTIPLE_REGISTERS;
  uint16_t data_len = modbus->write_data_len;
  // 编辑发送缓冲区
  modbus->tx.buffer[0] = id;
  modbus->tx.buffer[1] = MODBUS_FC_WRITE_MULTIPLE_REGISTERS;
  modbus->tx.buffer[2] = (address >> 8) & 0xFF;
  modbus->tx.buffer[3] = address & 0xFF;
  uint16_t reg_num = data_len / 2;
  modbus->tx.buffer[4] = (reg_num >> 8) & 0xFF;  // 寄存器数量
  modbus->tx.buffer[5] = reg_num & 0xFF;
  modbus->tx.buffer[6] = data_len & 0xFF;  // 数据字节数
  for (uint8_t i = 0; i < data_len; i++) {
    modbus->tx.buffer[7 + i] = modbus->write_data[i];
  }
  uint16_t crc = Modbus_Crc16(modbus->tx.buffer, 7 + data_len);
  modbus->tx.buffer[7 + data_len] = crc & 0xFF;  // 校验码低位在前
  modbus->tx.buffer[7 + data_len + 1] = (crc >> 8) & 0xFF;
  modbus->tx.target_len = 9 + data_len;
  // 记录待接收数据长度，用于发送完成后开启接收中断
  modbus->rx.target_len = 8;  // 应答格式固定为8字节
  // 发送数据
  modbus->count = 1;  // 待执行任务数量
  Modbus_Send(modbus, modbus->tx.buffer, modbus->tx.target_len);
}

/**
 * @brief 写入单个保持寄存器，2字节
 * @param modbus Modbus结构体指针
 * @param id 从站地址
 * @param address 寄存器地址
 * @note
 * 此函数使用modbus->write_data和modbus->write_data_len写入数据，前2字节有效
 */
void Modbus_Write_Reg(modbus_t* modbus, uint8_t id, uint16_t address) {
  modbus->function_code = MODBUS_FC_WRITE_SINGLE_REGISTER;
  // 编辑发送缓冲区
  modbus->tx.buffer[0] = id;
  modbus->tx.buffer[1] = MODBUS_FC_WRITE_SINGLE_REGISTER;
  modbus->tx.buffer[2] = (address >> 8) & 0xFF;
  modbus->tx.buffer[3] = address & 0xFF;
  modbus->tx.buffer[4] = modbus->write_data[0];
  modbus->tx.buffer[5] = modbus->write_data[1];
  uint16_t crc = Modbus_Crc16(modbus->tx.buffer, 6);
  modbus->tx.buffer[6] = crc & 0xFF;  // 校验码低位在前
  modbus->tx.buffer[7] = (crc >> 8) & 0xFF;
  modbus->tx.target_len = 8;
  // 记录待接收数据长度，用于发送完成后开启接收中断
  modbus->rx.target_len = 8;  // 应答格式固定为8字节
  // 发送数据
  modbus->count = 1;  // 待执行任务数量
  Modbus_Send(modbus, modbus->tx.buffer, modbus->tx.target_len);
}

/**
 * @brief 主循环发送完成处理函数，发送完成中断置标志位后进入
 * @param modbus Modbus结构体指针
 */
void Modbus_TxCplt_Process(modbus_t* modbus) {
  if (modbus->status != MODBUS_STATUS_SEND || modbus->count == 0) {
    return;
  }
  // 发送中断触发
  if (modbus->tx.flag.end == 1) {
    modbus->tx.flag.success = 1;
    // 记录实际发送数据长度
    modbus->tx.len = modbus->tx.target_len;
    modbus->status = MODBUS_STATUS_RECV;
    // 接收数据指针指向接收缓冲区
    modbus->rx.target_data = modbus->rx.buffer;
    Modbus_Recv(modbus, modbus->rx.target_data, modbus->rx.target_len);
  }
}

/**
 * @brief 主循环接收完成处理函数，接收完成中断置标志位后进入
 * @param modbus Modbus结构体指针
 */
void Modbus_RxCplt_Process(modbus_t* modbus) {
  if (modbus->status != MODBUS_STATUS_RECV || modbus->count == 0) {
    return;
  }
  // 检查是否超时
  if (HAL_GetTick() - modbus->rx.starttime_ms > MODBUS_FRAME_TIMEOUT_MS) {
    modbus->rx.flag.error = MODBUS_ERROR_RX_TIMEOUT;
    modbus->rx.flag.start = 0;
    HAL_UART_AbortReceive_IT(MODBUS_UART_HANDLE);
  }
  // 接收中断触发
  if (modbus->rx.flag.end == 1) {
    modbus->rx.flag.end = 0;
    // 校验CRC
    uint16_t crc = Modbus_Crc16(modbus->rx.buffer, modbus->rx.target_len - 2);
    modbus_test[0] = crc;
    uint16_t crc_rx =
        (modbus->rx.buffer[modbus->rx.target_len - 1] << 8) |
        modbus->rx.buffer[modbus->rx.target_len - 2];  // 校验码低位在前
    if (crc != crc_rx) {
      modbus->rx.flag.error = 3;
      modbus->count--;
      return;
    }
    // 记录实际接收数据长度
    modbus->rx.len = modbus->rx.target_len;
    // 根据功能码处理数据
    switch (modbus->function_code) {
      // 读取保持寄存器
      case MODBUS_FC_READ_HOLDING_REGISTERS:
        // 数据搬运
        memcpy(modbus->read_data, modbus->rx.buffer + 3, modbus->rx.len - 5);
        modbus->read_data_len = modbus->rx.len - 5;
        break;
      // 写入保持寄存器
      case MODBUS_FC_WRITE_SINGLE_REGISTER:
        break;
      // 写入多个保持寄存器
      case MODBUS_FC_WRITE_MULTIPLE_REGISTERS:
        break;

      default:
        break;
    }
    modbus->status = MODBUS_STATUS_IDLE;
    modbus->rx.flag.success = 1;
    modbus->count--;
  }
}

#endif
