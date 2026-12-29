/**
 * @file ack_message.hpp
 */
#pragma once

#include "message.hpp"

namespace mp {

enum class AckId : std::uint8_t {
  Ok = 0,
  InvalidArg,
  Busy,
  Failed,
};

class AckMessage final : public Message {
public:
  std::uint8_t ack_seq;
  AckId id;
  AckMessage(std::uint8_t seq_n) : Message(seq_n) {}
  AckMessage(std::uint8_t seq_n, std::uint8_t ack_seq_n, AckId aid)
      : Message(seq_n), ack_seq(ack_seq_n), id(aid) {}

  MessageType type() const override {return MessageType::Ack;}
  std::size_t serialized_size() const override { return 2; }
  
  CodecError serialize(std::span<std::uint8_t> out) const override;
  CodecError deserialize(std::span<const std::uint8_t> in) override;
};
} /* namespace mp */