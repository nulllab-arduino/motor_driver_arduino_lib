#pragma once

#ifndef _NULLLAB_MOTOR_DRIVER_H_
#define _NULLLAB_MOTOR_DRIVER_H_

/**
 * @file nulllab_motor_driver.h
 */

#include <WString.h>

#include <cstdint>

#include "esp_arduino_version.h"

#if ESP_ARDUINO_VERSION >= ESP_ARDUINO_VERSION_VAL(3, 0, 0)
#define EM_MCPWM_USE_NEW_API 1
#include "driver/mcpwm_prelude.h"
#else
#define EM_MCPWM_USE_NEW_API 0
#include "driver/mcpwm.h"
#endif

namespace nulllab {
/**
 * @~Chinese
 * @class Motor
 * @brief 两路PWM电机驱动类
 */
/**
 * @~English
 * @class Motor
 * @brief A two-channel PWM motor driver class.
 */
class Motor {
 public:
  /**
   * @~Chinese
   * @brief PWM的分辨率，决定了PWM占空比可调节的精细程度，单位为位，这里设置为10位。
   */
  /**
   * @~English
   * @brief The resolution of PWM, which determines the fine-tuning level of the PWM duty cycle, in bits. Here it is set to 10
   * bits.
   */
  static constexpr uint8_t kPwmResolution = 10;
  /**
   * @~Chinese
   * @brief PWM的频率，单位为赫兹，这里设置为75000赫兹，用于控制电机驱动的PWM信号频率。
   */
  /**
   * @~English
   * @brief The frequency of PWM, in Hertz. Here it is set to 75000 Hz, used to control the frequency of the PWM signal for
   * motor driving.
   */
  static constexpr uint32_t kPwmFrequency = 75000;
  /**
   * @~Chinese
   * @brief
   * MCPWM定时器的时钟分辨率，单位为赫兹，这里设置为80000000赫兹（80MHz），用于和PWM频率一起计算出每个PWM周期对应的计数值。
   */
  /**
   * @~English
   * @brief The clock resolution of the MCPWM timer, in Hertz. Here it is set to 80000000 Hz (80 MHz), used together with the
   * PWM frequency to calculate the tick count of each PWM period.
   */
  static constexpr uint32_t kPwmResolutionHz = 80000000;

  static_assert(kPwmResolution > 1, "kPwmResolution must be greater than 1");
  /**
   * @~Chinese
   * @brief 根据PWM分辨率计算出的最大PWM占空比数值。
   */
  /**
   * @~English
   * @brief The maximum PWM duty cycle value calculated based on the PWM resolution.
   */
  static constexpr int16_t kMaxPwmDuty = (1 << kPwmResolution) - 1;

  /**
   * @~Chinese
   * @brief 构造函数，用于创建一个 Motor 对象。
   * @param[in] positive_pin 电机正极引脚编号。
   * @param[in] negative_pin 电机负极引脚编号。
   */
  /**
   * @~English
   * @brief Constructor for creating an Motor object.
   * @param[in] positive_pin The pin number of the motor's positive pole.
   * @param[in] negative_pin The pin number of the motor's negative pole.
   */
  explicit Motor(const uint8_t positive_pin, const uint8_t negative_pin);

  ~Motor();

  Motor(const Motor&) = delete;
  Motor& operator=(const Motor&) = delete;

  /**
   * @~Chinese
   * @brief 初始化。
   */
  /**
   * @~English
   * @brief Initialize.
   */
  bool Init();

  /**
   * @~Chinese
   * @brief 释放资源。
   */
  /**
   * @~English
   * @brief Delete Initialize.
   */
  bool DelInit();

  /**
   * @~Chinese
   * @brief 直接设置电机的PWM占空比。
   * @param[in] pwm_duty PWM占空比（取值范围 -1023到1023）。正数代表正转，负数代表反转。
   */
  /**
   * @~English
   * @brief Set motor PWM directly.
   * @param[in] pwm_duty The duty cycle of PWM (the value range is from -1023 to 1023). A positive number represents forward
   * rotation, and a negative number represents revers
   * e rotation.
   */
  void RunPwmDuty(const int16_t pwm_duty);

  /**
   * @~Chinese
   * @brief 获取电机驱动器的PWM占空比。
   * @return PWM占空比（取值范围 -1023到1023）。正数代表正转，负数代表反转。
   */
  /**
   * @~English
   * @brief Get the PWM pwm_duty cycle of the motor driver.
   * @return The duty cycle of PWM (the value range is from -1023 to 1023). A positive number represents forward
   * rotation, and a negative number represents reverse rotation.
   */
  int16_t PwmDuty() const;

  /**
   * @~Chinese
   * @brief 停止电机运行。
   */
  /**
   * @~English
   * @brief Stop motor.
   */
  void Stop();

 private:
  const uint8_t positive_pin_ = 0xFF;
  const uint8_t negative_pin_ = 0xFF;
  int16_t pwm_duty_ = 0;
  int32_t idx_ = -1;

  void Release();

#if EM_MCPWM_USE_NEW_API

  mcpwm_timer_handle_t timer_ = nullptr;
  mcpwm_oper_handle_t oper_ = nullptr;
  mcpwm_cmpr_handle_t cmp_pos_ = nullptr;
  mcpwm_cmpr_handle_t cmp_neg_ = nullptr;
  mcpwm_gen_handle_t gen_pos_ = nullptr;
  mcpwm_gen_handle_t gen_neg_ = nullptr;

  void ApplyPwm(const uint32_t ticks_pos, const uint32_t ticks_neg);

#else
  mcpwm_unit_t unit_ = MCPWM_UNIT_0;
  mcpwm_timer_t timer_ = MCPWM_TIMER_0;

  void ApplyPwm(const float duty_pos, const float duty_neg);
#endif
};
}  // namespace nulllab

#endif