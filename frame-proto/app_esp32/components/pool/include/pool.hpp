/**
 * @file pool.hpp
 */
#pragma once

#include <array>
#include <atomic>
#include <bit>
#include <cstddef>
#include <cstdint>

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

template <std::size_t SlotSize, std::size_t SlotCount> class Pool {
public:
  Pool() = default;
  ~Pool() = default;

  Pool(const Pool &) = delete;
  Pool &operator=(const Pool &) = delete;
  Pool(Pool &&) = delete;
  Pool &operator=(Pool &&) = delete;

  PoolError acquire(PoolSlot &out) {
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

  PoolError release(std::uint8_t slot_id) {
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

  bool is_free(std::uint8_t slot_id) const;

private:
  static constexpr std::uint32_t kValidMask =
      (SlotCount == 32) ? 0xFFFFFFFFU : ((std::uint32_t{1} << SlotCount) - 1);
  std::array<std::array<std::uint8_t, SlotSize>, SlotCount> m_pool;
  std::atomic<std::uint32_t> m_mask{0};
};

} /* namespace mp */