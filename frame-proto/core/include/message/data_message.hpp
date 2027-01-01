/**
 * @file data_message.hpp
 */
#pragma once

#include "message.hpp"

#include <cstdint>
#include <cstddef>
#include <span>
#include <algorithm>

namespace mp {

class DataMessage final : public Message {
public:
  static constexpr std::size_t kMaxDataLen = 64;

  DataMessage(std::uint8_t seq_n) : Message(seq_n) {}
  DataMessage(std::uint8_t seq_n, std::span<const std::uint8_t> payload)
      : Message(seq_n), m_len(std::min(payload.size(), kMaxDataLen)){
    std::copy_n(payload.data(), m_len, m_payload.data());
  }

  std::span<const std::uint8_t> payload() const {
    return std::span{m_payload}.first(m_len);
  }

  std::size_t serialized_size() const override { return m_len; };
  MessageType type() const override { return MessageType::Data; }

  CodecError serialize(std::span<std::uint8_t> out) const override;
  CodecError deserialize(std::span<const std::uint8_t> in) override;

private:
  std::size_t m_len{0};
  std::array<std::uint8_t, kMaxDataLen> m_payload{};
};
} /* namespace mp */