/**
 * @file message.hpp
 */
#pragma once

#include <cstdint>
#include <cstddef>
#include <span>

namespace mp {

enum class CodecError : std::uint8_t {
  Ok = 0,
  InvalidArg,
  InvalidLength,
  InvalidCrc,
  BufferTooSmall,
  UnkownType,
};

enum class MessageType : std::uint8_t {
  Ack = 0x01,
  Cmd = 0x02,
  Ctrl = 0x03,
  Data = 0x04,
};

class Message {
public:

  std::uint8_t seq{0};

  Message() = default;
  Message(std::uint8_t seq_n) : seq(seq_n) {}
  virtual ~Message() = default;

  /**
   * @brief Returns the type of the message (MessageType).
   */
  virtual MessageType type() const = 0;

  /**
   * @brief Retruns the size of payload (MessageType dependent)
   */
  virtual std::size_t serialized_size() const = 0;

  /**
   * @brief Serialize message fields into payload
   */
  virtual CodecError serialize(std::span<std::uint8_t> out) const = 0;

  /**
   * @brief Desarilize data bytes into messages fields
   */
  virtual CodecError deserialize(std::span<const std::uint8_t> in) = 0;
};

} /* namespace mp */