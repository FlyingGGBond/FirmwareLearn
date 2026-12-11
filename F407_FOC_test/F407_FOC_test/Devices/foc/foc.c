#include "foc.h"

#include "as5600.h"
#include "math.h"
#include "time.h"

uint32_t motor_time = 0;

int8_t dir = 1;
float zero_electrical_angle = 0.0f;
float kp = 0.133f;
// float target_rad = 0.0f;

float speed = 1.0f;
uint32_t last_us = 0;
float target_angle = 0.1135f;
float voltage_limit = FOC_VOLTAGE_MAX;

float foc_test[10] = {0};

float foc_ElectricalAngle(float shaft_angle, int pole_pairs);
float foc_NormalizeAngle(float angle);
void foc_SetVoltage(float Uu, float Uv, float Uw);
void foc_SetPhaseVoltage(float Uq, float Ud, float angle);

void foc_init(void) {
  HAL_TIM_PWM_Start(FOC_U_HTIM, FOC_U_CHANNEL);
  HAL_TIM_PWM_Start(FOC_V_HTIM, FOC_V_CHANNEL);
  HAL_TIM_PWM_Start(FOC_W_HTIM, FOC_W_CHANNEL);
  __HAL_TIM_SET_COMPARE(FOC_U_HTIM, FOC_U_CHANNEL, 0);
  __HAL_TIM_SET_COMPARE(FOC_V_HTIM, FOC_V_CHANNEL, 0);
  __HAL_TIM_SET_COMPARE(FOC_W_HTIM, FOC_W_CHANNEL, 0);
}

// void foc_loop(void) {
// if (time_get_us() - motor_time < 100) {
//   return;
// }
// motor_time = time_get_us();
// foc_test[1] = foc_ElectricalAngle(as5600.data.angle_rad, 7);
// foc_SetPhaseVoltage(foc_test[0], 0, 3 * FOC_PI / 2);
// }

void foc_loop(void) {
  if (time_get_us() - motor_time < 1000) {
    return;
  }
  motor_time = time_get_us();
  foc_test[0] =
      FOC_CONSTRAIN(kp * (foc_test[2] - dir *
      as5600.data.angle_deg_continuous),
                    -FOC_VOLTAGE_MAX / 2, FOC_VOLTAGE_MAX / 2);
  // foc_test[0] = FOC_CONSTRAIN(
  //     0.001714f * (foc_test[3] - dir * as5600.data.speed_deg_s_filtered),
  //     -FOC_VOLTAGE_MAX / 2, FOC_VOLTAGE_MAX / 2);

  float electric_angle = foc_ElectricalAngle(as5600.data.angle_rad, 7);
  foc_SetPhaseVoltage(foc_test[0], 0, electric_angle);
}

/**
 * @brief 求解电角度
 * @param shaft_angle 转轴角度
 * @param pole_pairs 极对数
 * @return float 电角度
 */
float foc_ElectricalAngle(float shaft_angle, int pole_pairs) {
  // return shaft_angle * pole_pairs;
  return foc_NormalizeAngle((float)(dir * pole_pairs) * shaft_angle -
                            zero_electrical_angle);
}

/**
 * @brief 归一化角度到[0, 2PI]
 * @param angle 角度
 * @return float 归一化后的角度
 */
float foc_NormalizeAngle(float angle) {
  float normalized_angle = fmodf(angle, 2 * FOC_PI);
  return normalized_angle >= 0 ? normalized_angle
                               : (normalized_angle + 2 * FOC_PI);
}

/**
 * @brief 设置pwm占空比
 * @param Uu 电压U
 * @param Uv 电压V
 * @param Uw 电压W
 */
void foc_SetVoltage(float Uu, float Uv, float Uw) {
  Uu = FOC_CONSTRAIN(Uu, 0.0f, FOC_VOLTAGE_MAX);
  Uv = FOC_CONSTRAIN(Uv, 0.0f, FOC_VOLTAGE_MAX);
  Uw = FOC_CONSTRAIN(Uw, 0.0f, FOC_VOLTAGE_MAX);
  float dc_u = FOC_CONSTRAIN(Uu / FOC_VOLTAGE_POWER, 0.0f, 1.0f);
  float dc_v = FOC_CONSTRAIN(Uv / FOC_VOLTAGE_POWER, 0.0f, 1.0f);
  float dc_w = FOC_CONSTRAIN(Uw / FOC_VOLTAGE_POWER, 0.0f, 1.0f);
  __HAL_TIM_SET_COMPARE(FOC_U_HTIM, FOC_U_CHANNEL, dc_u * FOC_U_COMPARE_MAX);
  __HAL_TIM_SET_COMPARE(FOC_V_HTIM, FOC_V_CHANNEL, dc_v * FOC_V_COMPARE_MAX);
  __HAL_TIM_SET_COMPARE(FOC_W_HTIM, FOC_W_CHANNEL, dc_w * FOC_W_COMPARE_MAX);
}

void foc_SetPhaseVoltage(float Uq, float Ud, float angle) {
  angle = foc_NormalizeAngle(angle);
  // 帕克逆变换
  float alpha = -Uq * sinf(angle);
  float beta = Uq * cosf(angle);
  // 克拉克逆变换
  float Uu = alpha + FOC_VOLTAGE_POWER / 2.0f;
  float Uv = (sqrt(3.0f) * beta - alpha) / 2.0f + FOC_VOLTAGE_POWER / 2.0f;
  float Uw = (-alpha - sqrt(3.0f) * beta) / 2.0f + FOC_VOLTAGE_POWER / 2.0f;
  foc_SetVoltage(Uu, Uv, Uw);
}
