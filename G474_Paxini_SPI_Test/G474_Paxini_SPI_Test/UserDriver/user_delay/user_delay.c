#include "user_delay.h"

/**
 * @brief 初始化延时结构体
 *
 * @param delay_us 延时结构体指针
 */
void Delay_Us_Init(delay_us_t* delay_us) {
  HAL_TIM_Base_Start(delay_us->htim);
  __HAL_TIM_SET_COUNTER(delay_us->htim, 0);
}

/**
 * @brief 启动延时
 *
 * @param delay_us 延时结构体指针
 * @param delay_us 延时时间，单位：微秒
 */
void Delay_Us_Start(delay_us_t* delay_us, uint16_t delay_cnt) {
  if (delay_us->running == 1) {
    return;
  }
  delay_us->start_cnt = __HAL_TIM_GET_COUNTER(delay_us->htim);
  // 计算停止计数值
  delay_us->delay_cnt = delay_cnt;
  delay_us->running = 1;
}

/**
 * @brief 判断延时是否完成
 *
 * @param delay_us 延时结构体指针
 * @return int8_t 0:未完成 1:已完成 -1:延时未启动
 */
int8_t Delay_Us_IsDone(delay_us_t* delay_us) {
  if (delay_us->running == 1) {
    uint16_t cnt = (uint16_t)__HAL_TIM_GET_COUNTER(delay_us->htim);
    uint16_t diff = cnt - delay_us->start_cnt;
    if (diff >= delay_us->delay_cnt) {
      delay_us->running = 0;
      return 1;
    }
    return 0;
  } else {
    return -1;
  }
}

/**
 * @brief 停止延时
 * @param delay_us 延时结构体指针
 */
void Delay_Us_Stop(delay_us_t* delay_us) { delay_us->running = 0; }