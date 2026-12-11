#ifndef __MODBUS_MASTER_H__
#define __MODBUS_MASTER_H__

#include "usart.h"
// #define MODBUS_MASTER

#if defined(MODBUS_MASTER)

#define MODBUS_TIME_TYPE uint32_t

#define MODBUS_UART_HANDLE &huart1
#define MODBUS_DIR_SEND    GPIO_PIN_SET    // 发送模式
#define MODBUS_DIR_RECV    GPIO_PIN_RESET  // 接收模式

#define MODBUS_FRAME_TIMEOUT_MS 50U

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
  MODBUS_STATUS_IDLE = 0,
  MODBUS_STATUS_SEND = 1,
  MODBUS_STATUS_RECV = 2,
} modbus_status_t;

typedef enum {
  MODBUS_ERROR_NONE = 0,        // 无错误
  MODBUS_ERROR_INTERRUPT = 1,   // 中断错误
  MODBUS_ERROR_RX_TIMEOUT = 2,  // 超时错误
  MODBUS_ERROR_CRC = 3,         // 校验错误
  MODBUS_ERROR_OTHER = 4,       // 其他错误
} modbus_error_t;

typedef struct {
  uint8_t start;  // 中断开启
  uint8_t end;    // 中断关闭（触发）
  modbus_error_t error;
  uint8_t success;  // 1:成功 0:未完成
} modbus_flag_t;

typedef struct {
  uint8_t* target_data;           // 目标数据指针
  uint8_t target_len;             // 目标数据长度
  uint8_t len;                    // 实际数据长度
  uint8_t buffer[100];            // modbus缓冲区
  MODBUS_TIME_TYPE starttime_ms;  // modbus数据开始时间
  MODBUS_TIME_TYPE timeout_ms;    // modbus数据超时时间
  modbus_flag_t flag;             // 标志位
} modbus_frame_t;

typedef struct {
  Modbus_FunctionCode_t function_code;
  uint8_t count;            // 待执行任务数量
  modbus_status_t status;   // modbus状态
  uint16_t read_data_len;   // 成功读取数据长度
  uint8_t read_data[256];   // 成功读取的数据
  uint16_t write_data_len;  // 待写入数据长度
  uint8_t write_data[256];  // 待写入的数据
  modbus_frame_t tx;
  modbus_frame_t rx;
} modbus_t;

extern void HAL_Modbus_TxCpltCallback(modbus_t* modbus);
extern void HAL_Modbus_RxCpltCallback(modbus_t* modbus);
extern void Modbus_Read_Regs(modbus_t* modbus, uint8_t id, uint16_t address,
                             uint16_t reg_num);
extern void Modbus_Write_Reg(modbus_t* modbus, uint8_t id, uint16_t address);
extern void Modbus_Write_Regs(modbus_t* modbus, uint8_t id, uint16_t address);
extern void Modbus_TxCplt_Process(modbus_t* modbus);
extern void Modbus_RxCplt_Process(modbus_t* modbus);

#endif

#endif