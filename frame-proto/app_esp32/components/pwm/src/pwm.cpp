/**
 * @file pwm.cpp
 */
#include "pwm.hpp"

#include <driver/ledc.h>

namespace mp {

namespace {

constexpr ledc_mode_t kLedcMode = LEDC_LOW_SPEED_MODE;

PwmError map_esp_err(esp_err_t err) {
  if (err == ESP_OK) {
    return PwmError::Ok;
  }
  if (err == ESP_ERR_INVALID_ARG) {
    return PwmError::InvalidArg;
  }
  return PwmError::Fail;
}

} /* namespace */

PwmError PwmChannel::init(const PwmChannelConfig &cfg) {
  if (m_state != PwmChannelState::Init) {
    return PwmError::InvalidState;
  }

  if (cfg.gpio_num < 0 || cfg.freq_hz == 0 || cfg.channel >= LEDC_CHANNEL_MAX ||
      cfg.timer >= LEDC_TIMER_MAX || cfg.resolution_bits == 0 ||
      cfg.resolution_bits >= LEDC_TIMER_BIT_MAX) {
    return PwmError::InvalidArg;
  }

  ledc_timer_config_t timer_cfg{};
  timer_cfg.speed_mode = kLedcMode;
  timer_cfg.duty_resolution =
      static_cast<ledc_timer_bit_t>(cfg.resolution_bits);
  timer_cfg.timer_num = static_cast<ledc_timer_t>(cfg.timer);
  timer_cfg.freq_hz = cfg.freq_hz;
  timer_cfg.clk_cfg = LEDC_AUTO_CLK;

  esp_err_t err = ledc_timer_config(&timer_cfg);
  if (err != ESP_OK) {
    return map_esp_err(err);
  }

  ledc_channel_config_t ch_cfg{};
  ch_cfg.gpio_num = cfg.gpio_num;
  ch_cfg.speed_mode = kLedcMode;
  ch_cfg.channel = static_cast<ledc_channel_t>(cfg.channel);
  ch_cfg.intr_type = LEDC_INTR_DISABLE;
  ch_cfg.timer_sel = static_cast<ledc_timer_t>(cfg.timer);
  ch_cfg.duty = 0;
  ch_cfg.hpoint = 0;

  err = ledc_channel_config(&ch_cfg);
  if (err != ESP_OK) {
    return map_esp_err(err);
  }

  const std::uint32_t idle_level = cfg.idle_high ? 1U : 0U;
  err = ledc_stop(kLedcMode, static_cast<ledc_channel_t>(cfg.channel),
                  idle_level);
  if (err != ESP_OK) {
    return map_esp_err(err);
  }

  m_channel = cfg.channel;
  m_resolution_bits = cfg.resolution_bits;
  m_duty = 0;
  m_idle_high = cfg.idle_high;
  m_state = PwmChannelState::Disabled;
  return PwmError::Ok;
}

PwmError PwmChannel::apply_duty(std::uint8_t duty) {
  const std::uint32_t max_duty = (std::uint32_t{1} << m_resolution_bits) - 1U;
  const std::uint32_t raw_duty =
      (static_cast<std::uint32_t>(duty) * max_duty) / 255U;

  const auto ch = static_cast<ledc_channel_t>(m_channel);
  esp_err_t err = ledc_set_duty(kLedcMode, ch, raw_duty);
  if (err != ESP_OK) {
    return map_esp_err(err);
  }

  err = ledc_update_duty(kLedcMode, ch);
  if (err != ESP_OK) {
    return map_esp_err(err);
  }

  return PwmError::Ok;
}

PwmError PwmChannel::set_duty(std::uint8_t duty) {
  if (m_state != PwmChannelState::Enabled) {
    return PwmError::InvalidState;
  }

  const PwmError err = apply_duty(duty);
  if (err != PwmError::Ok) {
    return err;
  }

  m_duty = duty;
  return PwmError::Ok;
}

PwmError PwmChannel::enable() {
  if (m_state != PwmChannelState::Disabled) {
    return PwmError::InvalidState;
  }

  const PwmError err = apply_duty(m_duty);
  if (err != PwmError::Ok) {
    return err;
  }

  m_state = PwmChannelState::Enabled;
  return PwmError::Ok;
}

PwmError PwmChannel::disable() {
  if (m_state != PwmChannelState::Enabled) {
    return PwmError::InvalidState;
  }

  const auto ch = static_cast<ledc_channel_t>(m_channel);
  const std::uint32_t idle_level = m_idle_high ? 1U : 0U;
  const esp_err_t err = ledc_stop(kLedcMode, ch, idle_level);
  if (err != ESP_OK) {
    return map_esp_err(err);
  }

  m_state = PwmChannelState::Disabled;
  return PwmError::Ok;
}

} /* namespace mp */