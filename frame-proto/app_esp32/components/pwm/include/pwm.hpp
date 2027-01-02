/**
 * @file pwm.hpp
 */
#pragma once

#include "i_pwm.hpp"

#include <cstdint>

namespace mp {

struct PwmChannelConfig {
  int gpio_num{-1};
  std::uint8_t channel{0};
  std::uint8_t timer{0};
  std::uint32_t freq_hz{5000};
  std::uint8_t resolution_bits{8};
  bool idle_high{false};
};

enum class PwmChannelState : std::uint8_t {
  Init = 0x00,
  Enabled = 0x01,
  Disabled = 0x02,
};

class PwmChannel final : public IPwmChannel {
public:
  PwmChannel() = default;
  ~PwmChannel() override = default;

  PwmChannel(const PwmChannel &) = delete;
  PwmChannel &operator=(const PwmChannel &) = delete;
  PwmChannel(PwmChannel &&) = delete;
  PwmChannel &operator=(PwmChannel &&) = delete;

  PwmError init(const PwmChannelConfig &cfg);

  PwmError enable() override;
  PwmError disable() override;

  PwmError set_duty(std::uint8_t duty) override;
  std::uint8_t duty() const override { return m_duty; }
  std::uint8_t channel() const override { return m_channel; }

private:
  PwmError apply_duty(std::uint8_t duty);

  std::uint8_t m_duty{0};
  std::uint8_t m_channel{0};
  std::uint8_t m_resolution_bits{8};
  bool m_idle_high{false};
  PwmChannelState m_state{PwmChannelState::Init};
};

} /* namespace mp */