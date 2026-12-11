#include "irq_dispatch.h"

/**
 * @brief 接收完成回调函数
 * @note 标记接收数据状态
 * @param huart UART句柄指针
 * @return None
 */
void HAL_UART_RxCpltCallback(UART_HandleTypeDef* huart) {
  if (huart == PAXINI_HANDLE) {
    Paxini_UART_RxCpltCallback();
  }
}

/**
 * @brief 发送完成回调函数
 * @note
 * @param huart UART句柄指针
 * @return None
 */
void HAL_UART_TxCpltCallback(UART_HandleTypeDef* huart) {
  if (huart == PAXINI_HANDLE) {
    Paxini_UART_TxCpltCallback();
  }
}