#include "paxini_spi.h"

#include "user_delay.h"

#ifdef PAXINI_TEST
#include "dwt.h"
#endif

// 测试用数组
uint32_t paxini_test[10] = {0};

// us延时定时器,仅用于该驱动
static delay_us_t delay = {0};

// 读取过程数据缓冲区
uint8_t send_buffer[10] = {0};
uint8_t recv_buffer[1024] = {0};

// // CRC校验表
// uint8_t Check_Table[] = {
//     0x00, 0xC0, 0xC1, 0x01, 0xC3, 0x03, 0x02, 0xC2, 0xC6, 0x06, 0x07, 0xC7,
//     0x05, 0xC5, 0xC4, 0x04, 0xCC, 0x0C, 0x0D, 0xCD, 0x0F, 0xCF, 0xCE, 0x0E,
//     0x0A, 0xCA, 0xCB, 0x0B, 0xC9, 0x09, 0x08, 0xC8, 0xD8, 0x18, 0x19, 0xD9,
//     0x1B, 0xDB, 0xDA, 0x1A, 0x1E, 0xDE, 0xDF, 0x1F, 0xDD, 0x1D, 0x1C, 0xDC,
//     0x14, 0xD4, 0xD5, 0x15, 0xD7, 0x17, 0x16, 0xD6, 0xD2, 0x12, 0x13, 0xD3,
//     0x11, 0xD1, 0xD0, 0x10, 0xF0, 0x30, 0x31, 0xF1, 0x33, 0xF3, 0xF2, 0x32,
//     0x36, 0xF6, 0xF7, 0x37, 0xF5, 0x35, 0x34, 0xF4, 0x3C, 0xFC, 0xFD, 0x3D,
//     0xFF, 0x3F, 0x3E, 0xFE, 0xFA, 0x3A, 0x3B, 0xFB, 0x39, 0xF9, 0xF8, 0x38,
//     0x28, 0xE8, 0xE9, 0x29, 0xEB, 0x2B, 0x2A, 0xEA, 0xEE, 0x2E, 0x2F, 0xEF,
//     0x2D, 0xED, 0xEC, 0x2C, 0xE4, 0x24, 0x25, 0xE5, 0x27, 0xE7, 0xE6, 0x26,
//     0x22, 0xE2, 0xE3, 0x23, 0xE1, 0x21, 0x20, 0xE0, 0xA0, 0x60, 0x61, 0xA1,
//     0x63, 0xA3, 0xA2, 0x62, 0x66, 0xA6, 0xA7, 0x67, 0xA5, 0x65, 0x64, 0xA4,
//     0x6C, 0xAC, 0xAD, 0x6D, 0xAF, 0x6F, 0x6E, 0xAE, 0xAA, 0x6A, 0x6B, 0xAB,
//     0x69, 0xA9, 0xA8, 0x68, 0x78, 0xB8, 0xB9, 0x79, 0xBB, 0x7B, 0x7A, 0xBA,
//     0xBE, 0x7E, 0x7F, 0xBF, 0x7D, 0xBD, 0xBC, 0x7C, 0xB4, 0x74, 0x75, 0xB5,
//     0x77, 0xB7, 0xB6, 0x76, 0x72, 0xB2, 0xB3, 0x73, 0xB1, 0x71, 0x70, 0xB0,
//     0x50, 0x90, 0x91, 0x51, 0x93, 0x53, 0x52, 0x92, 0x96, 0x56, 0x57, 0x97,
//     0x55, 0x95, 0x94, 0x54, 0x9C, 0x5C, 0x5D, 0x9D, 0x5F, 0x9F, 0x9E, 0x5E,
//     0x5A, 0x9A, 0x9B, 0x5B, 0x99, 0x59, 0x58, 0x98, 0x88, 0x48, 0x49, 0x89,
//     0x4B, 0x8B, 0x8A, 0x4A, 0x4E, 0x8E, 0x8F, 0x4F, 0x8D, 0x4D, 0x4C, 0x8C,
//     0x44, 0x84, 0x85, 0x45, 0x87, 0x47, 0x46, 0x86, 0x82, 0x42, 0x43, 0x83,
//     0x41, 0x81, 0x80, 0x40};

// uint8_t Paxini_SPI_Check(uint8_t* buffer, uint16_t len) {
//   uint8_t check = 0xff;
//   uint16_t table_index = 0;
//   while (len--) {
//     table_index = check ^ *buffer++;
//     check = Check_Table[table_index];
//   }
//   return check;
// }

/**
 * @brief 初始化定时器延时功能
 * @retval None
 */
void Paxini_SPI_Init(void) {
  // 初始化延时定时器
  delay.htim = PAXINI_SPI_DELAY_TIM;
  Delay_Us_Init(&delay);

#ifdef PAXINI_TEST
  DWT_Init();
#endif
}

/**
 * @brief 非阻塞延时us
 * @param us 延时时间，单位：us
 * @retval 1: 延时完成, 0: 延时未完成
 */
uint8_t Paxini_SPI_DelayUs_NonBlock(uint16_t us) {
  // 启动延时定时器后，延时完成之前，自动跳过Delay_Us_Start
  Delay_Us_Start(&delay, us);
  return Delay_Us_IsDone(&delay);
}

/**
 * @brief 片选选中spi从机
 * @param module_id 模块ID
 * @retval None
 */
void Paxini_SPI_Cs_Low(uint8_t module_id) {
  // 片选号 = 模块ID + 1
  uint8_t cs_num = module_id + 1;
  // 片选号三位对应引脚状态
  HAL_GPIO_WritePin(PAXINI_SPI_CS1_PORT, PAXINI_SPI_CS1_PIN,
                    (cs_num & (1 << 0)) ? GPIO_PIN_SET : GPIO_PIN_RESET);
  HAL_GPIO_WritePin(PAXINI_SPI_CS2_PORT, PAXINI_SPI_CS2_PIN,
                    (cs_num & (1 << 1)) ? GPIO_PIN_SET : GPIO_PIN_RESET);
  HAL_GPIO_WritePin(PAXINI_SPI_CS3_PORT, PAXINI_SPI_CS3_PIN,
                    (cs_num & (1 << 2)) ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

/**
 * @brief 片选释放从机
 * @retval None
 */
void Paxini_SPI_Cs_High(void) {
  // 所有片选拉高
  HAL_GPIO_WritePin(PAXINI_SPI_CS1_PORT, PAXINI_SPI_CS1_PIN, GPIO_PIN_SET);
  HAL_GPIO_WritePin(PAXINI_SPI_CS2_PORT, PAXINI_SPI_CS2_PIN, GPIO_PIN_SET);
  HAL_GPIO_WritePin(PAXINI_SPI_CS3_PORT, PAXINI_SPI_CS3_PIN, GPIO_PIN_SET);
}

/**
 * @brief 处理读取到的数据，仅保留Fz数据
 * @param len 数据长度
 * @param paxini spi从机结构体指针
 * @retval None
 * @warning ！！！未做溢出保护！！！
 */
void Paxini_SPI_GetData(uint16_t len, Paxini_SPI_t* paxini) {
  for (uint16_t i = 0; i < len; i++) {
    paxini->read_data[i] = (uint8_t)recv_buffer[i * 3 + 1 + 2];
  }
}

/**
 * @brief 读取从机数据
 * @param paxini spi从机结构体指针
 * @param addr 读取地址
 * @param len 读取长度
 * @retval None
 * @warning ！！！未做读取/接收中断重置！！！
 */
void Paxini_SPI_Read(Paxini_SPI_t* paxini, uint16_t addr, uint16_t len) {
#ifdef PAXINI_TEST
  paxini_test[3] = DWT_GetCycle();
#endif

  // 重置读取状态
  paxini->read_flag = 1;
  paxini->read_state = PAXINI_SPI_STATE_CS_LOW;
}

/**
 * @brief 读取合力数据
 * @param paxini spi从机结构体指针
 * @retval None
 */
void Paxini_SPI_Read_Holistic(Paxini_SPI_t* paxini) {
  paxini->read_addr = PAXINI_SPI_HOLISTIC_ADDR;
  paxini->read_len = 3;
  Paxini_SPI_Read(paxini, paxini->read_addr, paxini->read_len);
}

/**
 * @brief 读取指定点数据
 * @param paxini spi从机结构体指针
 * @param point_index 点索引
 * @retval None
 */
void Paxini_SPI_Read_Point(Paxini_SPI_t* paxini, uint8_t point_index) {
  paxini->read_addr = PAXINI_SPI_POINTS_ADDR + (point_index - 1) * 3;
  paxini->read_len = 3;
  Paxini_SPI_Read(paxini, paxini->read_addr, paxini->read_len);
}

/**
 * @brief 读取多点数据
 * @param paxini spi从机结构体指针
 * @param start_index 开始点索引
 * @param end_index 结束点索引
 * @retval None
 */
void Paxini_SPI_Read_Points(Paxini_SPI_t* paxini, uint8_t start_index,
                            uint8_t end_index) {
  paxini->read_addr = PAXINI_SPI_POINTS_ADDR + (start_index - 1) * 3;
  paxini->read_len = (end_index - start_index + 1) * 3;
  Paxini_SPI_Read(paxini, paxini->read_addr, paxini->read_len);
}

/**
 * @brief 读取通信状态机
 * @param paxini spi从机结构体指针
 * @param addr 读取地址
 * @param len 读取长度
 * @retval None
 */
void Paxini_SPI_Read_State(Paxini_SPI_t* paxini, uint16_t addr, uint16_t len) {
#ifdef PAXINI_TEST
  paxini_test[0] = DWT_GetCycle();
#endif

  switch (paxini->read_state) {
    // 选中从机，后等待8us
    case PAXINI_SPI_STATE_CS_LOW:
      Paxini_SPI_Cs_Low(paxini->module_id);
      if (Paxini_SPI_DelayUs_NonBlock(8) == 1) {
        paxini->read_state = PAXINI_SPI_STATE_TX_START;
      }
      break;
    // 发送数据
    case PAXINI_SPI_STATE_TX_START:
      // 重置发送完成标志位
      paxini->tx_done = 0;
      // 编辑发送缓冲区
      send_buffer[0] = PAXINI_SPI_CMD_BYTE;
      *(uint16_t*)(send_buffer + 1) = addr;
      *(uint16_t*)(send_buffer + 3) = len;
      // 开启发送
      HAL_SPI_Transmit_IT(paxini->spi, send_buffer, 5);
      paxini->read_state = PAXINI_SPI_STATE_TX_WAIT;
      break;
    // 等待发送完成，后等待25us
    case PAXINI_SPI_STATE_TX_WAIT:
      if (paxini->tx_done == 1) {
        if (Paxini_SPI_DelayUs_NonBlock(25) == 1) {
          paxini->read_state = PAXINI_SPI_STATE_RX_START;
        }
      }
      break;
    // 接收数据
    case PAXINI_SPI_STATE_RX_START:
      paxini->rx_done = 0;
      HAL_SPI_Receive_IT(paxini->spi, recv_buffer, len + 2);
      paxini->read_state = PAXINI_SPI_STATE_RX_WAIT;
      break;
    // 等待接收完成，后等待25us
    case PAXINI_SPI_STATE_RX_WAIT:
      if (paxini->rx_done == 1) {
        if (Paxini_SPI_DelayUs_NonBlock(25) == 1) {
          paxini->read_state = PAXINI_SPI_STATE_CS_HIGH;
        }
      }
      break;
    // 释放从机，后等待8us
    case PAXINI_SPI_STATE_CS_HIGH:
      Paxini_SPI_Cs_High();
      if (Paxini_SPI_DelayUs_NonBlock(8) == 1) {
        paxini->read_state = PAXINI_SPI_STATE_COMPLETE;
      }
      break;
    // 完成读取
    case PAXINI_SPI_STATE_COMPLETE:
      if (paxini->read_flag == 1) {
        paxini->read_flag = 0;
        // 处理数据,仅保留Fz数据,
        // 如果需要Fx、Fy可修改GetData函数的实现
        Paxini_SPI_GetData(len, paxini);
        paxini->read_done = 1;

#ifdef PAXINI_TEST
        paxini_test[4] = DWT_GetCycle();
        paxini_test[5] =
            DWT_CalcTimeUs(paxini_test[3], paxini_test[4], 170000000);
#endif
      }
      break;
    default:
      break;
  }

#ifdef PAXINI_TEST
  paxini_test[1] = DWT_GetCycle();
  paxini_test[2] = DWT_CalcTimeUs(paxini_test[0], paxini_test[1], 170000000);
#endif
}

/**
 * @brief 发送完成回调函数，用于设置发送完成标志位为1
 * @param paxini spi从机结构体指针
 * @retval None
 */
void Paxini_SPI_TxCpltCallback(Paxini_SPI_t* paxini) { paxini->tx_done = 1; }
/**
 * @brief 接收完成回调函数，用于设置接收完成标志位为1
 * @param paxini spi从机结构体指针
 * @retval None
 */
void Paxini_SPI_RxCpltCallback(Paxini_SPI_t* paxini) { paxini->rx_done = 1; }