/**
 * @file i_pwm.hpp
 */
#pragma once

#include <cstdint>

namespace mp {

enum class PwmError : std::uint8_t {
  Ok = 0x00,
  InvalidArg = 0x01,
  InvalidState = 0x02,
  Fail = 0x03,
};

class IPwmChannel {
public:
  virtual ~IPwmChannel() = default;
  virtual PwmError set_duty(std::uint8_t duty) = 0;
  virtual std::uint8_t get_duty() const = 0;
};
} /* namespace mp */