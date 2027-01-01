/**
 * @file pool.hpp
 */
#pragma once

#include "i_pool.hpp"

#include <array>
#include <atomic>
#include <bit>
#include <cstddef>

namespace mp {

template <std::size_t SlotSize, std::size_t SlotCount>
class Pool : public IPool {
public:
  static_assert(SlotSize > 0, "SlotSize must be > 0");
  static_assert(SlotCount > 0 && SlotCount <= 32, "SlotCount must be 1..32");

  Pool() = default;
  ~Pool() = default;

  Pool(const Pool &) = delete;
  Pool &operator=(const Pool &) = delete;
  Pool(Pool &&) = delete;
  Pool &operator=(Pool &&) = delete;

  PoolError acquire(PoolSlot &out) override {
    std::uint32_t expected = m_mask.load(std::memory_order_relaxed);
    while (1) {
      const std::uint32_t free = (~expected) & kValidMask;
      if (free == 0U) {
        return PoolError::Busy;
      }

      const std::uint8_t id = static_cast<std::uint8_t>(std::countr_zero(free));
      const std::uint32_t desired = expected | (std::uint32_t{1} << id);

      if (m_mask.compare_exchange_weak(expected, desired,
                                       std::memory_order_acquire,
                                       std::memory_order_relaxed)) {
        out.id = id;
        out.data = m_pool[id];
        return PoolError::Ok;
      }
    }
  }

  PoolError release(std::uint8_t slot_id) override {
    if (slot_id >= SlotCount) {
      return PoolError::InvalidArg;
    }

    const std::uint32_t bit = std::uint32_t{1} << slot_id;
    std::uint32_t expected = m_mask.load(std::memory_order_relaxed);
    while (1) {
      if ((expected & bit) == 0U) {
        return PoolError::InvalidState;
      }

      const std::uint32_t desired = expected & ~bit;
      if (m_mask.compare_exchange_weak(expected, desired,
                                       std::memory_order_release,
                                       std::memory_order_relaxed)) {
        return PoolError::Ok;
      }
    }
  }

private:
  static constexpr std::uint32_t kValidMask =
      (SlotCount == 32) ? 0xFFFFFFFFU : ((std::uint32_t{1} << SlotCount) - 1);
  std::array<std::array<std::uint8_t, SlotSize>, SlotCount> m_pool{};
  std::atomic<std::uint32_t> m_mask{0};
};

} /* namespace mp */