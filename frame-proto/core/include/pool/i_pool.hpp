/**
 * @file i_pool.hpp
 */
#pragma once

#include <cstdint>
#include <span>

namespace mp {

enum class PoolError : std::uint8_t {
  Ok = 0x00,
  InvalidArg = 0x01,
  InvalidState = 0x02,
  Busy = 0x03,
  Failed = 0x04,
};

struct PoolSlot {
  std::uint8_t id{0};
  std::span<std::uint8_t> data{};
};

class IPool {
public:
  virtual ~IPool() = default;
  virtual PoolError acquire(PoolSlot &out) = 0;
  virtual PoolError release(std::uint8_t slot_id) = 0;
};

} /* namespace mp */