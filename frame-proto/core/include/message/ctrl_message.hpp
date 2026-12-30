/**
 * @file ctrl_message.hpp
 */
#pragma once

#include "message.hpp"
#include "message/message.hpp"

#include <cstdint>
#include <cstddef>
#include <span>

namespace mp {

enum class CtrlId : std::uint8_t {
  Ping = 0x01,
  Pong = 0x02,
};

class CtrlMessage final : public Message {
public:
  CtrlId id{};

  CtrlMessage(std::uint8_t seq_n) : Message(seq_n) {}
  CtrlMessage(std::uint8_t seq_n, CtrlId cid) : Message(seq_n), id(cid) {}

  MessageType type() const override {return MessageType::Ctrl;}
  std::size_t serialized_size() const override { return 1; }

  CodecError serialize(std::span<std::uint8_t> out) const override;
  CodecError deserialize(std::span<const std::uint8_t> in) override;
};
} /* namespace mp */
