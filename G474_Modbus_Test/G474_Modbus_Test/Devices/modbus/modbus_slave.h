#ifndef __MODBUS_SLAVE_H__
#define __MODBUS_SLAVE_H__

#include "modbus_register.h"
#include "usart.h"

#define MODBUS_SLAVE

#if defined(MODBUS_SLAVE)

#define MODBUS_TIME_TYPE uint16_t  // 时间类型（us）

#define MODBUS_UART_HANDLE &huart1
#define MODBUS_DIR_SEND    GPIO_PIN_SET    // 发送模式
#define MODBUS_DIR_RECV    GPIO_PIN_RESET  // 接收模式
#define MODBUS_REG_PTR     modbus_register

#define MODBUS_ID          2U
#define MODBUS_REG_START   30000U
#define MODBUS_REG_END     40000U
#define MODBUS_MAX_REG_NUM 100U  // 单次操作最大寄存器数量
// #define MODBUS_CHAR_GAP_TIMEOUT_US  750U   // 字符间隔超时时间（us）
#define MODBUS_FRAME_GAP_TIMEOUT_US 2000U  // 帧间隔超时时间（us）

/**
 * @brief Modbus RTU 功能码枚举
 */
typedef enum {
  MODBUS_FC_READ_COILS = 0x01,                // 读线圈
  MODBUS_FC_READ_DISCRETE_INPUTS = 0x02,      // 读离散输入
  MODBUS_FC_READ_HOLDING_REGISTERS = 0x03,    // 读保持寄存器（√）
  MODBUS_FC_READ_INPUT_REGISTERS = 0x04,      // 读输入寄存器
  MODBUS_FC_WRITE_SINGLE_COIL = 0x05,         // 写单个线圈
  MODBUS_FC_WRITE_SINGLE_REGISTER = 0x06,     // 写单个保持寄存器（√）
  MODBUS_FC_WRITE_MULTIPLE_COILS = 0x0F,      // 写多个线圈
  MODBUS_FC_WRITE_MULTIPLE_REGISTERS = 0x10,  // 写多个保持寄存器（√）
} Modbus_FunctionCode_t;

typedef enum {
  // MODBUS_STATUS_IDLE = 0,
  MODBUS_STATUS_RECV_ID,
  MODBUS_STATUS_RECV_DATA,
  // MODBUS_STATUS_SEND,
} modbus_status_t;

typedef enum {
  MODBUS_ERROR_NONE = 0,        // 无错误
  MODBUS_ERROR_INTERRUPT = 1,   // 中断错误
  MODBUS_ERROR_RX_TIMEOUT = 2,  // 超时错误
  MODBUS_ERROR_CRC = 3,         // 校验错误
  MODBUS_ERROR_OTHER = 4,       // 其他错误
} modbus_error_t;

typedef struct {
  uint8_t frame_start;  // 帧开始标志位
  uint8_t frame_end;    // 帧结束标志位
  uint8_t start;        // 中断开启
  uint8_t end;          // 中断关闭（触发）
  modbus_error_t error;
  uint8_t success;
} modbus_flag_t;

typedef struct {
  uint8_t buffer_len;             // 缓冲区数据长度
  uint8_t buffer[100];            // modbus缓冲区
  MODBUS_TIME_TYPE starttime_us;  // modbus数据开始时间
  MODBUS_TIME_TYPE timeout_us;    // modbus数据超时时间
  modbus_flag_t flag;             // 标志位
} modbus_frame_t;

typedef struct {
  uint8_t id;
  uint16_t* reg_addr;  // 目标寄存器地址
  uint16_t reg_num;    // 目标寄存器数量
  Modbus_FunctionCode_t function_code;
  modbus_status_t status;  // modbus状态
  uint16_t read_data_len;  // 数据长度
  uint8_t read_data[256];
  uint16_t write_data_len;
  uint8_t write_data[256];
  modbus_frame_t tx;
  modbus_frame_t rx;
} modbus_t;

extern void Modbus_Slave_Init(modbus_t* modbus);
extern void HAL_Modbus_TxCpltCallback(modbus_t* modbus);
extern void HAL_Modbus_RxCpltCallback(modbus_t* modbus);
extern void Modbus_TxCplt_Process(modbus_t* modbus);
extern void Modbus_RxCplt_Process(modbus_t* modbus);

#endif
#endif