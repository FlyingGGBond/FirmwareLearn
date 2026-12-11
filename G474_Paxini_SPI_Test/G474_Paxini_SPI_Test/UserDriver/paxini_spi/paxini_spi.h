#ifndef __PAXINI_SPI_H__
#define __PAXINI_SPI_H__

#include "gpio.h"
#include "spi.h"

// #define PAXINI_TEST  // 测试模式，注释掉即可关闭测试

#define PAXINI_SPI_DELAY_TIM &htim6  // 用于us延时的定时器

// 从机CS引脚定义
#define PAXINI_SPI_CS1_PORT GPIOB
#define PAXINI_SPI_CS1_PIN  GPIO_PIN_5
#define PAXINI_SPI_CS2_PORT GPIOB
#define PAXINI_SPI_CS2_PIN  GPIO_PIN_6
#define PAXINI_SPI_CS3_PORT GPIOB
#define PAXINI_SPI_CS3_PIN  GPIO_PIN_7

#define PAXINI_SPI_CMD_BYTE (0x7b | (1 << 7))  // 读取数据，功能码字节(0xfb)

#define PAXINI_SPI_HOLISTIC_ADDR 1008  // 合力值起始地址
#define PAXINI_SPI_POINTS_ADDR   1038  // 点值起始地址

// 通信状态机
typedef enum {
  PAXINI_SPI_STATE_CS_LOW = 0,  // 片选选中从机
  PAXINI_SPI_STATE_TX_START,    // 开启发送
  PAXINI_SPI_STATE_TX_WAIT,     // 等待发送完成
  PAXINI_SPI_STATE_RX_START,    // 开启接收
  PAXINI_SPI_STATE_RX_WAIT,     // 等待接收完成
  PAXINI_SPI_STATE_CS_HIGH,     // 片选释放从机
  PAXINI_SPI_STATE_COMPLETE,    // 完成读取
} Paxini_SPI_State;

typedef struct {
  // 配置
  uint8_t module_id;       // 从机模组号，可通过paxini上位机设置
  SPI_HandleTypeDef* spi;  // spi句柄指针
  uint16_t read_addr;      // 读取地址
  uint16_t read_len;       // 读取长度
  // 读取过程变量
  Paxini_SPI_State read_state;  // 读取状态机
  uint8_t read_data[256];       // 读取数据缓存
  // 标志位
  uint8_t read_flag;  // 读取标志位，避免重复处理数据
  uint8_t read_done;  // 读取完成标志位
  uint16_t tx_done;   // 发送完成标志位
  uint16_t rx_done;   // 接收完成标志位
} Paxini_SPI_t;

extern uint32_t paxini_test[10];  // 测试用数组

extern void Paxini_SPI_Init(void);
extern void Paxini_SPI_Read(Paxini_SPI_t* paxini, uint16_t addr, uint16_t len);

extern void Paxini_SPI_Read_Holistic(Paxini_SPI_t* paxini);
extern void Paxini_SPI_Read_Point(Paxini_SPI_t* paxini, uint8_t point_index);
extern void Paxini_SPI_Read_Points(Paxini_SPI_t* paxini, uint8_t start_index,
                                   uint8_t end_index);
extern void Paxini_SPI_Read_State(Paxini_SPI_t* paxini, uint16_t addr,
                                  uint16_t len);

extern void Paxini_SPI_TxCpltCallback(Paxini_SPI_t* paxini);
extern void Paxini_SPI_RxCpltCallback(Paxini_SPI_t* paxini);
#endif
