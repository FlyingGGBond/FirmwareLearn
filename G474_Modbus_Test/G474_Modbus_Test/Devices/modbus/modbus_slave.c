#include "modbus_slave.h"

#include "gettime.h"

#if defined(MODBUS_SLAVE)

uint32_t modbus_test[20] = {0};
uint8_t recv_byte = 0;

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

void Modbus_Slave_Init(modbus_t* modbus) {
  modbus->id = MODBUS_ID;
  GetTime_Init();
  modbus->rx.timeout_us = MODBUS_FRAME_GAP_TIMEOUT_US;
  HAL_GPIO_WritePin(RS485_EN_GPIO_Port, RS485_EN_Pin, MODBUS_DIR_RECV);
  modbus->status = MODBUS_STATUS_RECV_ID;
  recv_byte = 0;
  HAL_StatusTypeDef status =
      HAL_UART_Receive_IT(MODBUS_UART_HANDLE, &recv_byte, 1);
  if (status == HAL_OK) {
    modbus->rx.flag.start = 1;
  } else {
    modbus->rx.flag.error = MODBUS_ERROR_INTERRUPT;
  }
}

/**
 * @brief 发送数据
 * @param modbus Modbus结构体指针
 * @param data 数据缓冲区
 * @param len 数据字节长度
 */
void Modbus_Send(modbus_t* modbus, uint8_t* data, uint16_t len) {
  // 重置标志位
  modbus->tx.flag.start = 0;
  modbus->tx.flag.end = 0;
  modbus->tx.flag.error = MODBUS_ERROR_NONE;
  modbus->tx.flag.success = 0;
  // 开启发送中断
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
  modbus->rx.flag.start = 0;
  modbus->rx.flag.end = 0;
  modbus->rx.flag.error = MODBUS_ERROR_NONE;
  modbus->rx.flag.success = 0;
  // 开启接收中断
  modbus->rx.starttime_us = GetTime_GetCycle_Us();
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
 * @brief 主循环发送完成处理函数，发送完成中断置标志位后进入
 * @param modbus Modbus结构体指针
 */
void Modbus_TxCplt_Process(modbus_t* modbus) {
  if (modbus->tx.flag.end == 1) {
    modbus->tx.flag.end = 0;
    modbus->tx.flag.success = 1;
    modbus->status = MODBUS_STATUS_RECV_ID;
    modbus->rx.flag.frame_start = 0;
    recv_byte = 0;
    modbus->rx.buffer_len = 0;
    Modbus_Recv(modbus, &recv_byte, 1);
  }
}

/**
 * @brief 主循环接收完成处理函数，接收完成中断置标志位后进入
 * @param modbus Modbus结构体指针
 */
void Modbus_RxCplt_Process(modbus_t* modbus) {
  MODBUS_TIME_TYPE time_diff_us =
      GetTime_GetCycle_Us() - modbus->rx.starttime_us;
  // 超时处理
  if (time_diff_us > modbus->rx.timeout_us) {
    modbus->rx.starttime_us = GetTime_GetCycle_Us();
    // 超时为异常干扰,帧长度不足4字节
    if (modbus->rx.buffer_len < 4) {
      modbus_test[1]++;
      modbus->status = MODBUS_STATUS_RECV_ID;
      modbus->rx.flag.frame_start = 0;
      recv_byte = 0;
      modbus->rx.buffer_len = 0;
      Modbus_Recv(modbus, &recv_byte, 1);
      return;
    }
    // 超时为帧结束
    if (modbus->rx.flag.frame_start == 1) {
      modbus->rx.flag.frame_start = 0;
      // 校验
      uint16_t crc = Modbus_Crc16(modbus->rx.buffer, modbus->rx.buffer_len - 2);
      uint16_t crc_rx = (modbus->rx.buffer[modbus->rx.buffer_len - 1] << 8) |
                        modbus->rx.buffer[modbus->rx.buffer_len - 2];
      // 校验失败，重头开始接收帧
      if (crc != crc_rx) {
        modbus_test[2]++;
        modbus->rx.flag.error = MODBUS_ERROR_CRC;
        modbus->status = MODBUS_STATUS_RECV_ID;
        recv_byte = 0;
        modbus->rx.buffer_len = 0;
        Modbus_Recv(modbus, &recv_byte, 1);
        return;
      }
      modbus->rx.flag.frame_end = 1;
      modbus->function_code = modbus->rx.buffer[1];
    }
  }
  if ((GetTime_GetCycle_Us() - modbus->rx.starttime_us) > 10000) {
    modbus->rx.starttime_us = GetTime_GetCycle_Us();
    // 定期超时重置接收
    modbus_test[3]++;
    HAL_UART_AbortReceive_IT(MODBUS_UART_HANDLE);
    modbus->status = MODBUS_STATUS_RECV_ID;
    modbus->rx.flag.frame_start = 0;
    recv_byte = 0;
    modbus->rx.buffer_len = 0;
    Modbus_Recv(modbus, &recv_byte, 1);
    return;
  }
  // 接收帧结束，编辑发送帧
  if (modbus->rx.flag.frame_end == 1) {
    modbus->rx.flag.frame_end = 0;
    switch (modbus->function_code) {
      case MODBUS_FC_READ_HOLDING_REGISTERS: {
        // 检查目标寄存器地址与数量是否超出范围
        uint16_t reg_addr = (modbus->rx.buffer[2] << 8) | modbus->rx.buffer[3];
        uint16_t reg_num = (modbus->rx.buffer[4] << 8) | modbus->rx.buffer[5];
        if (reg_addr < MODBUS_REG_START || reg_addr >= MODBUS_REG_END ||
            reg_num > MODBUS_MAX_REG_NUM) {
          modbus->status = MODBUS_STATUS_RECV_ID;
          modbus->rx.flag.frame_start = 0;
          recv_byte = 0;
          modbus->rx.buffer_len = 0;
          Modbus_Recv(modbus, &recv_byte, 1);
          return;
        }
        // 记录目标寄存器地址与数量
        modbus->reg_addr = MODBUS_REG_PTR + (reg_addr - MODBUS_REG_START);
        modbus->reg_num = reg_num;
        // 编辑发送帧
        modbus->tx.buffer[0] = modbus->id;             // 从站ID
        modbus->tx.buffer[1] = modbus->function_code;  // 功能码
        modbus->tx.buffer_len = 2;
        uint8_t data_len = (uint8_t)(modbus->reg_num * 2);
        modbus->tx.buffer[2] = data_len;  // 数据长度
        modbus->tx.buffer_len += 1;
        for (uint8_t i = 0; i < modbus->reg_num; i++) {
          modbus->tx.buffer[3 + i * 2] =
              (modbus->reg_addr[i] >> 8) & 0xFF;  // 数据高字节
          modbus->tx.buffer[4 + i * 2] =
              modbus->reg_addr[i] & 0xFF;  // 数据低字节
          modbus->tx.buffer_len += 2;
        }
        break;
      }
      case MODBUS_FC_WRITE_SINGLE_REGISTER: {
        // 检查目标寄存器地址与数量是否超出范围
        uint16_t reg_addr = (modbus->rx.buffer[2] << 8) | modbus->rx.buffer[3];
        if (reg_addr < MODBUS_REG_START || reg_addr >= MODBUS_REG_END) {
          modbus->status = MODBUS_STATUS_RECV_ID;
          modbus->rx.flag.frame_start = 0;
          recv_byte = 0;
          modbus->rx.buffer_len = 0;
          Modbus_Recv(modbus, &recv_byte, 1);
          return;
        }
        // 记录目标寄存器地址与数量
        modbus->reg_addr = MODBUS_REG_PTR + (reg_addr - MODBUS_REG_START);
        modbus->reg_num = 1;
        // 将接收的数据写入目标寄存器
        modbus->reg_addr[0] =
            (modbus->rx.buffer[4] << 8) | modbus->rx.buffer[5];
        // 编辑发送帧
        modbus->tx.buffer[0] = modbus->id;             // 从站ID
        modbus->tx.buffer[1] = modbus->function_code;  // 功能码
        modbus->tx.buffer_len = 2;
        modbus->tx.buffer[2] = (reg_addr >> 8) & 0xFF;  // 寄存器地址高字节
        modbus->tx.buffer[3] = reg_addr & 0xFF;         // 寄存器地址低字节
        modbus->tx.buffer_len += 2;
        modbus->tx.buffer[4] = (modbus->reg_addr[0] >> 8) & 0xFF;  // 数据高字节
        modbus->tx.buffer[5] = modbus->reg_addr[0] & 0xFF;         // 数据低字节
        modbus->tx.buffer_len += 2;
        break;
      }
      case MODBUS_FC_WRITE_MULTIPLE_REGISTERS: {
        // 检查目标寄存器地址与数量是否超出范围
        uint16_t reg_addr = (modbus->rx.buffer[2] << 8) | modbus->rx.buffer[3];
        uint16_t reg_num = (modbus->rx.buffer[4] << 8) | modbus->rx.buffer[5];
        // uint8_t data_len = modbus->rx.buffer[6];
        if (reg_addr < MODBUS_REG_START || reg_addr >= MODBUS_REG_END ||
            reg_num > MODBUS_MAX_REG_NUM) {
          modbus->status = MODBUS_STATUS_RECV_ID;
          modbus->rx.flag.frame_start = 0;
          recv_byte = 0;
          modbus->rx.buffer_len = 0;
          Modbus_Recv(modbus, &recv_byte, 1);
          return;
        }
        // 记录目标寄存器地址与数量
        modbus->reg_addr = MODBUS_REG_PTR + (reg_addr - MODBUS_REG_START);
        modbus->reg_num = reg_num;
        // 将接收的数据写入目标寄存器
        for (uint8_t i = 0; i < modbus->reg_num; i++) {
          modbus->reg_addr[i] = (modbus->rx.buffer[7 + i * 2] << 8) |
                                modbus->rx.buffer[8 + i * 2];
        }
        // 编辑发送帧
        modbus->tx.buffer[0] = modbus->id;             // 从站ID
        modbus->tx.buffer[1] = modbus->function_code;  // 功能码
        modbus->tx.buffer_len = 2;
        modbus->tx.buffer[2] = (reg_addr >> 8) & 0xFF;  // 寄存器地址高字节
        modbus->tx.buffer[3] = reg_addr & 0xFF;         // 寄存器地址低字节
        modbus->tx.buffer_len += 2;
        modbus->tx.buffer[4] =
            (modbus->reg_num >> 8) & 0xFF;              // 寄存器数量高字节
        modbus->tx.buffer[5] = modbus->reg_num & 0xFF;  // 寄存器数量低字节
        modbus->tx.buffer_len += 2;
        break;
      }

      default:
        break;
    }
    // 统一计算CRC
    uint16_t crc = Modbus_Crc16(modbus->tx.buffer, modbus->tx.buffer_len);
    modbus->tx.buffer[modbus->tx.buffer_len] = crc & 0xFF;  // CRC低字节
    modbus->tx.buffer[modbus->tx.buffer_len + 1] =
        (crc >> 8) & 0xFF;  // CRC高字节
    modbus->tx.buffer_len += 2;
    // 发送应答
    Modbus_Send(modbus, modbus->tx.buffer, modbus->tx.buffer_len);
  }

  // 未触发接收完成中断，直接返回
  if (modbus->rx.flag.end != 1) {
    return;
  }
  modbus->rx.starttime_us = GetTime_GetCycle_Us();
  modbus->rx.flag.end = 0;
  // 根据当前状态处理
  switch (modbus->status) {
    // 状态：监听ID字节
    case MODBUS_STATUS_RECV_ID:
      // 接收不是ID，重置接收
      if (recv_byte != modbus->id) {
        recv_byte = 0;
        modbus->rx.buffer_len = 0;
        Modbus_Recv(modbus, &recv_byte, 1);
        return;
      }
      modbus->rx.buffer[modbus->rx.buffer_len] = recv_byte;
      modbus->rx.buffer_len++;
      modbus->rx.flag.frame_start = 1;
      modbus->rx.flag.frame_end = 0;
      modbus->status = MODBUS_STATUS_RECV_DATA;
      Modbus_Recv(modbus, &recv_byte, 1);
      break;
    // 状态：监听剩余帧内容
    case MODBUS_STATUS_RECV_DATA:
      modbus->rx.buffer[modbus->rx.buffer_len] = recv_byte;
      modbus->rx.buffer_len++;
      Modbus_Recv(modbus, &recv_byte, 1);
      break;

    default:
      break;
  }
}

#endif
