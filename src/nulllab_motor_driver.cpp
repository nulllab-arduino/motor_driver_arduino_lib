/**
 * @file nulllab_motor_driver.cpp
 */

#include "nulllab_motor_driver.h"

#include <Arduino.h>

#include <algorithm>

namespace nulllab {

namespace {
constexpr int32_t kMotorCount = 4;
bool g_used[kMotorCount] = {};

int32_t FindMotorSlot() {
  auto it = std::find_if(g_used, g_used + kMotorCount, [](const bool used) { return !used; });
  if (it == g_used + kMotorCount) {
    return -1;
  }
  return static_cast<int32_t>(it - g_used);
}
}  // namespace

Motor::Motor(const uint8_t positive_pin, const uint8_t negative_pin)
    : positive_pin_(positive_pin), negative_pin_(negative_pin) {
}

Motor::~Motor() {
  Release();
}

void Motor::Release() {
#if EM_MCPWM_USE_NEW_API
  if (timer_ != NULL) {
    mcpwm_timer_start_stop(timer_, MCPWM_TIMER_STOP_EMPTY);
  }

  if (gen_pos_ != NULL) {
    mcpwm_del_generator(gen_pos_);
    gen_pos_ = NULL;
  }

  if (gen_neg_ != NULL) {
    mcpwm_del_generator(gen_neg_);
    gen_neg_ = NULL;
  }

  if (cmp_pos_ != NULL) {
    mcpwm_del_comparator(cmp_pos_);
    cmp_pos_ = NULL;
  }

  if (cmp_neg_ != NULL) {
    mcpwm_del_comparator(cmp_neg_);
    cmp_neg_ = NULL;
  }

  if (oper_ != NULL) {
    mcpwm_del_operator(oper_);
    oper_ = NULL;
  }

  if (timer_ != NULL) {
    mcpwm_del_timer(timer_);
    timer_ = NULL;
  }

#else
  if (idx_ >= 0 && idx_ < kMotorCount) {
    mcpwm_stop(unit_, timer_);
  }

#endif
  if (idx_ >= 0 && idx_ < kMotorCount) {
    g_used[idx_] = false;
    idx_ = -1;
  }
  pwm_duty_ = 0;
}

bool Motor::Init() {
  if (idx_ >= 0) {
    return true;
  }
  const int32_t idx = FindMotorSlot();
  if (idx < 0) {
    return false;
  }
  idx_ = idx;
  g_used[idx_] = true;

  const uint32_t group = idx / 2;

#if EM_MCPWM_USE_NEW_API
  mcpwm_timer_config_t timer_config = {};
  timer_config.group_id = group;
  timer_config.clk_src = MCPWM_TIMER_CLK_SRC_DEFAULT;
  timer_config.resolution_hz = kPwmResolutionHz;
  timer_config.period_ticks = kPwmResolutionHz / kPwmFrequency;
  timer_config.count_mode = MCPWM_TIMER_COUNT_MODE_UP;
  if (mcpwm_new_timer(&timer_config, &timer_) != ESP_OK) {
    Release();
    return false;
  }

  mcpwm_operator_config_t oper_config = {};
  oper_config.group_id = group;
  if (mcpwm_new_operator(&oper_config, &oper_) != ESP_OK) {
    Release();
    return false;
  }
  if (mcpwm_operator_connect_timer(oper_, timer_) != ESP_OK) {
    Release();
    return false;
  }

  mcpwm_comparator_config_t cmp_config = {};
  cmp_config.flags.update_cmp_on_tez = true;
  if (mcpwm_new_comparator(oper_, &cmp_config, &cmp_pos_) != ESP_OK) {
    Release();
    return false;
  }
  if (mcpwm_new_comparator(oper_, &cmp_config, &cmp_neg_) != ESP_OK) {
    Release();
    return false;
  }

  mcpwm_generator_config_t gen_pos_config = {};
  gen_pos_config.gen_gpio_num = positive_pin_;
  if (mcpwm_new_generator(oper_, &gen_pos_config, &gen_pos_) != ESP_OK) {
    Release();
    return false;
  }

  mcpwm_generator_config_t gen_neg_config = {};
  gen_neg_config.gen_gpio_num = negative_pin_;
  if (mcpwm_new_generator(oper_, &gen_neg_config, &gen_neg_) != ESP_OK) {
    Release();
    return false;
  }

  if (mcpwm_generator_set_action_on_timer_event(
          gen_pos_, MCPWM_GEN_TIMER_EVENT_ACTION(MCPWM_TIMER_DIRECTION_UP, MCPWM_TIMER_EVENT_EMPTY, MCPWM_GEN_ACTION_HIGH)) !=
      ESP_OK) {
    Release();
    return false;
  }
  if (mcpwm_generator_set_action_on_compare_event(
          gen_pos_, MCPWM_GEN_COMPARE_EVENT_ACTION(MCPWM_TIMER_DIRECTION_UP, cmp_pos_, MCPWM_GEN_ACTION_LOW)) != ESP_OK) {
    Release();
    return false;
  }
  if (mcpwm_generator_set_action_on_timer_event(
          gen_neg_, MCPWM_GEN_TIMER_EVENT_ACTION(MCPWM_TIMER_DIRECTION_UP, MCPWM_TIMER_EVENT_EMPTY, MCPWM_GEN_ACTION_HIGH)) !=
      ESP_OK) {
    Release();
    return false;
  }
  if (mcpwm_generator_set_action_on_compare_event(
          gen_neg_, MCPWM_GEN_COMPARE_EVENT_ACTION(MCPWM_TIMER_DIRECTION_UP, cmp_neg_, MCPWM_GEN_ACTION_LOW)) != ESP_OK) {
    Release();
    return false;
  }

  if (mcpwm_timer_enable(timer_) != ESP_OK) {
    Release();
    return false;
  }

  if (mcpwm_timer_start_stop(timer_, MCPWM_TIMER_START_NO_STOP) != ESP_OK) {
    Release();
    return false;
  }

#else
  static const mcpwm_unit_t kUnits[] = {MCPWM_UNIT_0, MCPWM_UNIT_1};
  static const mcpwm_timer_t kTimers[] = {MCPWM_TIMER_0, MCPWM_TIMER_1};
  static const mcpwm_io_signals_t kIoPos[] = {MCPWM0A, MCPWM1A};
  static const mcpwm_io_signals_t kIoNeg[] = {MCPWM0B, MCPWM1B};

  const uint32_t slot = idx % 2;
  unit_ = kUnits[group];
  timer_ = kTimers[slot];
  if (mcpwm_gpio_init(unit_, kIoPos[slot], positive_pin_) != ESP_OK) {
    Release();
    return false;
  }
  if (mcpwm_gpio_init(unit_, kIoNeg[slot], negative_pin_) != ESP_OK) {
    Release();
    return false;
  }

  mcpwm_config_t timer_config = {};
  timer_config.frequency = kPwmFrequency;
  timer_config.cmpr_a = 0;
  timer_config.cmpr_b = 0;
  timer_config.counter_mode = MCPWM_UP_COUNTER;
  timer_config.duty_mode = MCPWM_DUTY_MODE_0;
  if (mcpwm_init(unit_, timer_, &timer_config) != ESP_OK) {
    Release();
    return false;
  }

  if (mcpwm_start(unit_, timer_) != ESP_OK) {
    Release();
    return false;
  }
#endif
  RunPwmDuty(0);
  return true;
}

bool Motor::DelInit() {
  if (idx_ < 0) {
    return false;
  }
  RunPwmDuty(0);
  Release();
  return true;
}

#if EM_MCPWM_USE_NEW_API
void Motor::ApplyPwm(const uint32_t ticks_pos, const uint32_t ticks_neg) {
  if (timer_ == nullptr) {
    return;
  }
  mcpwm_comparator_set_compare_value(cmp_pos_, ticks_pos);
  mcpwm_comparator_set_compare_value(cmp_neg_, ticks_neg);
}

#else
void Motor::ApplyPwm(const float duty_pos, const float duty_neg) {
  if (idx_ < 0) {
    return;
  }
  mcpwm_set_duty(unit_, timer_, MCPWM_OPR_A, duty_pos);
  mcpwm_set_duty_type(unit_, timer_, MCPWM_OPR_A, MCPWM_DUTY_MODE_0);
  mcpwm_set_duty(unit_, timer_, MCPWM_OPR_B, duty_neg);
  mcpwm_set_duty_type(unit_, timer_, MCPWM_OPR_B, MCPWM_DUTY_MODE_0);
}
#endif

void Motor::RunPwmDuty(const int16_t pwm_duty) {
  pwm_duty_ = constrain(pwm_duty, -kMaxPwmDuty, kMaxPwmDuty);
  const uint32_t duty = static_cast<uint32_t>(pwm_duty_ >= 0 ? pwm_duty_ : -pwm_duty_);

#if EM_MCPWM_USE_NEW_API
  const uint32_t ticks = duty * (kPwmResolutionHz / kPwmFrequency - 1) / static_cast<uint32_t>(kMaxPwmDuty);
  if (pwm_duty_ > 0) {
    ApplyPwm(ticks, 0);
  } else if (pwm_duty_ < 0) {
    ApplyPwm(0, ticks);
  } else {
    ApplyPwm(0, 0);
  }

#else
  const float ticks = 100.0f * static_cast<float>(duty) / static_cast<float>(kMaxPwmDuty);
  if (pwm_duty_ > 0) {
    ApplyPwm(ticks, 0.0f);
  } else if (pwm_duty_ < 0) {
    ApplyPwm(0.0f, ticks);
  } else {
    ApplyPwm(0.0f, 0.0f);
  }

#endif
}

int16_t Motor::PwmDuty() const {
  return pwm_duty_;
}

void Motor::Stop() {
  RunPwmDuty(0);
}

}  // namespace nulllab