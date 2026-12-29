/**
 * @file ack_message.cpp
 */
#include "message/ack_message.hpp"
#include "message/message.hpp"

namespace mp {

static constexpr bool is_valid_id(std::uint8_t raw) {
  switch (static_cast<AckId>(raw)) {
  case AckId::Ok:
  case AckId::InvalidArg:
  case AckId::Busy:
  case AckId::Failed:
    return true;
  }
  return false;
}

CodecError AckMessage::serialize(std::span<std::uint8_t> out) const {
  if (out.size() < serialized_size()) {
    return CodecError::BufferTooSmall;
  }

  out[0] = ack_seq;
  out[1] = static_cast<std::uint8_t>(id);
  return CodecError::Ok;
}

CodecError AckMessage::deserialize(std::span<const std::uint8_t> in) {
  if(in.size() != serialized_size()) {
    return CodecError::InvalidLength;
  }

  if (!is_valid_id(in[1])) {
    return CodecError::InvalidArg;
  }
  ack_seq = in[0];
  id = static_cast<AckId>(in[1]);
  return CodecError::Ok;
} 

}