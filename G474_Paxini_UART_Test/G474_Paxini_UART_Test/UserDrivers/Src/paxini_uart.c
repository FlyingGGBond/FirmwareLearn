#include "paxini_uart.h"

// 实例化Paxini UART
Paxini_UART paxini_uart_0 = {0};

// 全局变量
// *接收中断标志位
volatile uint8_t paxini_uart_recv_flag = 0;

// 测试变量
uint32_t paxini_uart_test[10] = {0};

/**
 * @brief 初始化Paxini UART
 * @note 初始化各实例的发送帧
 * @param None
 * @return None
 */
void Paxini_UART_Init(void) {
  // *初始化实例paxini_uart_0
  // **初始化发送帧
  paxini_uart_0.send_buf[0] = 0x55;           // 帧头字节1
  paxini_uart_0.send_buf[1] = 0xAA;           // 帧头字节2
  paxini_uart_0.send_buf[2] = 0x09;           // 帧长度[low]
  paxini_uart_0.send_buf[3] = 0x00;           // 帧长度[high]
  paxini_uart_0.send_buf[4] = PAXINI_ADDR_0;  // 设备地址
  paxini_uart_0.send_buf[5] = 0x00;           // 预留
  paxini_uart_0.send_buf[6] = 0xFB;           // 功能码
  paxini_uart_0.send_buf[7] = 0x0E;           // 数据地址[low]
  paxini_uart_0.send_buf[8] = 0x04;           // 数据地址
  paxini_uart_0.send_buf[9] = 0x00;           // 数据地址
  paxini_uart_0.send_buf[10] = 0x00;          // 数据地址[high]
  // paxini_uart_0.send_buf[11] = 0x5D;          // 读取字节数[low]
  // paxini_uart_0.send_buf[12] = 0x00;          // 读取字节数[high]
  paxini_uart_0.send_buf[11] = 0x5C;  // 读取字节数[low]
  paxini_uart_0.send_buf[12] = 0x01;  // 读取字节数[high]
  // paxini_uart_0.send_buf[13] = 0x8B;  // LRC校验
  paxini_uart_0.send_buf[13] = 0x8B;  // LRC校验
  // **初始化设备地址
  paxini_uart_0.addr = PAXINI_ADDR_0;
  // **初始化接收状态
  paxini_uart_0.recv_status = PAXINI_UART_RECV_HEAD_FIRST;

  // *开启接收中断
  HAL_UART_Receive_IT(PAXINI_HANDLE, &paxini_uart_0.recv_byte, 1);
}

/**
 * @brief 获取Paxini UART数据（外部接口）
 * @note 发送对应实例的数据请求帧
 * @note 中断放置在UserCommon.c中
 * @param paxini_uart Paxini UART实例指针
 * @return 成功返回0，发送失败返回-1
 */
uint8_t Paxini_UART_Get_Data(Paxini_UART* paxini_uart) {
  paxini_uart_test[0] = DWT_GetCycle();
  // *接收状态切换为接收帧头首字节
  paxini_uart->recv_status = PAXINI_UART_RECV_HEAD_FIRST;
  // *发送数据请求帧
  HAL_StatusTypeDef send_status = HAL_UART_Transmit_IT(
      PAXINI_HANDLE, paxini_uart->send_buf, PAXINI_SEND_BUFFER_SIZE);
  if (send_status != HAL_OK) {
    return -1;
  }

  return 0;
}

/**
 * @brief 保存Paxini UART接收数据
 * @note 保存接收数据到对应实例的Paxini_UART_Data结构体
 * @param paxini_uart Paxini UART实例指针
 * @return None
 */
void Paxini_UART_Save_Data(Paxini_UART* paxini_uart) {
  uint8_t* rx_buffer_p = &paxini_uart->recv_buf[PAXINI_RECV_HEAD_SIZE];
  uint8_t x, y, z, index;
  x = y = z = index = 0;
  for (uint8_t i = 0; i < PAXINI_RECV_DATA_SIZE / 3; i++) {
    paxini_uart->data.X[i] = rx_buffer_p[i * 3];
    paxini_uart->data.Y[i] = rx_buffer_p[i * 3 + 1];
    paxini_uart->data.Z[i] = rx_buffer_p[i * 3 + 2];
    if (paxini_uart->data.Z[i] > z) {
      index = i + 1;
      x = paxini_uart->data.X[i];
      y = paxini_uart->data.Y[i];
      z = paxini_uart->data.Z[i];
    }
  }
  paxini_uart->data.index = index;
  paxini_uart->data.x = x;
  paxini_uart->data.y = y;
  paxini_uart->data.z = z;
}

/**
 * @brief 处理Paxini UART接收数据（外部接口）
 * @note 处理接收数据，根据接收状态标志paxini_uart_recv_flag进行处理
 * @param paxini_uart Paxini UART实例指针
 * @return None
 */
void Paxini_UART_Recv(Paxini_UART* paxini_uart) {
  // *处理接收数据
  switch (paxini_uart->recv_status) {
    // **接收帧头首字节
    case PAXINI_UART_RECV_HEAD_FIRST:
      // **判断是否为帧头首字节
      if (paxini_uart->recv_byte == 0xAA) {
        // ***状态切换为接收帧头剩余字节
        paxini_uart->recv_status = PAXINI_UART_RECV_HEAD_REST;
        // ***将接收的字节赋值给帧头首字节
        paxini_uart->recv_buf[0] = paxini_uart->recv_byte;
        // ***开启接收帧头剩余字节中断
        HAL_UART_Receive_IT(PAXINI_HANDLE, &paxini_uart->recv_buf[1],
                            PAXINI_RECV_HEAD_SIZE - 1);
      } else {
        // ***状态切换为接收帧头首字节
        paxini_uart->recv_status = PAXINI_UART_RECV_HEAD_FIRST;
        // ***帧头首字节设为0
        paxini_uart->recv_buf[0] = 0;
        // ***接收帧头首字节
        HAL_UART_Receive_IT(PAXINI_HANDLE, &paxini_uart->recv_byte, 1);
      }
      break;
    // **接收帧头剩余字节
    case PAXINI_UART_RECV_HEAD_REST:
      // **判断是否为设备地址
      if (paxini_uart->recv_buf[4] == paxini_uart->addr) {
        // ***状态切换为接收数据帧
        paxini_uart->recv_status = PAXINI_UART_RECV_DATA;
        // ***开启接收数据帧中断
        HAL_UART_Receive_IT(PAXINI_HANDLE,
                            &paxini_uart->recv_buf[PAXINI_RECV_HEAD_SIZE],
                            PAXINI_RECV_DATA_SIZE + 1);
      } else {
        // ***状态切换为接收帧头首字节
        paxini_uart->recv_status = PAXINI_UART_RECV_HEAD_FIRST;
        // ***帧头首字节设为0
        paxini_uart->recv_buf[0] = 0;
        // ***接收帧头首字节
        HAL_UART_Receive_IT(PAXINI_HANDLE, &paxini_uart->recv_byte, 1);
      }
      break;
    // **接收数据帧
    case PAXINI_UART_RECV_DATA:
      // **保存数据
      Paxini_UART_Save_Data(paxini_uart);
      // **状态切换为接收帧头首字节
      paxini_uart->recv_status = PAXINI_UART_RECV_HEAD_FIRST;
      // **帧头首字节设为0
      paxini_uart->recv_buf[0] = 0;
      paxini_uart_test[1] = DWT_GetCycle();
      paxini_uart_test[2] =
          DWT_CalcTimeUs(paxini_uart_test[0], paxini_uart_test[1], 170000000);
      // **接收帧头首字节
      HAL_UART_Receive_IT(PAXINI_HANDLE, &paxini_uart->recv_byte, 1);

      break;
    default:
      break;
  }
}

/**
 * @brief Paxini UART接收完成回调函数（外部接口）
 * @note 标记接收数据状态
 * @param None
 * @return None
 */
void Paxini_UART_RxCpltCallback(void) {
  // 标记接收到数据
  paxini_uart_recv_flag = 1;
}

/**
 * @brief Paxini UART发送完成回调函数（外部接口）
 * @note
 * @param None
 * @return None
 */
void Paxini_UART_TxCpltCallback(void) {}
