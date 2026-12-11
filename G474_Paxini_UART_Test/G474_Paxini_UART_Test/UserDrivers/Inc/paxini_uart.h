#ifndef PAXINI_UART_H
#define PAXINI_UART_H

#include "dwt.h"
#include "paxini_uart_config.h"
#include "usart.h"

#define PAXINI_SEND_BUFFER_SIZE 14  // 发送缓冲区大小
#define PAXINI_RECV_HEAD_SIZE   14  // 接收帧头大小
// #define PAXINI_RECV_DATA_SIZE   93  // 接收数据大小,阵列点*3
#define PAXINI_RECV_DATA_SIZE 348  // 接收数据大小,阵列点*3
#define PAXINI_RECV_BUFFER_SIZE                    \
  (PAXINI_RECV_HEAD_SIZE + PAXINI_RECV_DATA_SIZE + \
   1)  // 接收缓冲区大小,帧头+数据+校验

// 数据结构体
typedef struct {
  uint8_t index;
  uint8_t x;
  uint8_t y;
  uint8_t z;
  // uint8_t X[31];
  // uint8_t Y[31];
  // uint8_t Z[31];
  uint8_t X[116];
  uint8_t Y[116];
  uint8_t Z[116];
} Paxini_UART_Data;

// 接收中断状态
typedef enum {
  PAXINI_UART_SEND = 0,
  PAXINI_UART_RECV_HEAD_FIRST,
  PAXINI_UART_RECV_HEAD_REST,
  PAXINI_UART_RECV_DATA,
} Paxini_UART_Recv_Status;

// 主结构体
typedef struct {
  uint8_t addr;  // 设备地址
  // Paxini_UART_State state;  // 状态机
  Paxini_UART_Data data;                      // 处理后的数据
  Paxini_UART_Recv_Status recv_status;        // 接收状态
  uint8_t send_buf[PAXINI_SEND_BUFFER_SIZE];  // 发送缓冲区
  uint8_t recv_buf[PAXINI_RECV_BUFFER_SIZE];  // 接收缓冲区
  uint8_t recv_byte;                          // 接收缓冲字节
  // uint8_t recv_flag;

  // uint8_t recv_buf_index;

  // uint32_t last_time;
} Paxini_UART;

extern volatile uint8_t paxini_uart_recv_flag;
extern Paxini_UART paxini_uart_0;
extern uint32_t paxini_uart_test[10];

extern void Paxini_UART_Init(void);
extern uint8_t Paxini_UART_Get_Data(Paxini_UART* paxini_uart);
extern void Paxini_UART_Recv(Paxini_UART* paxini_uart);
extern void Paxini_UART_RxCpltCallback(void);
extern void Paxini_UART_TxCpltCallback(void);

#endif
