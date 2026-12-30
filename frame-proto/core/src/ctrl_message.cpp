/**
 * @file ctrl_message.cpp
 */
#include "message/ctrl_message.hpp"
#include "message/message.hpp"

namespace mp {

static bool is_valid_id(std::uint8_t raw) {
  switch (static_cast<CtrlId>(raw)) {
  case CtrlId::Ping:
  case CtrlId::Pong:
    return true;
  }
  return false;
}

CodecError CtrlMessage::serialize(std::span<std::uint8_t> out) const {
  if (out.size() < serialized_size()) {
    return CodecError::BufferTooSmall;
  }
  out[0] = static_cast<std::uint8_t>(id);
  return CodecError::Ok;
}

CodecError CtrlMessage::deserialize(std::span<const std::uint8_t> in) {
  if (in.size() != serialized_size()) {
    return CodecError::InvalidLength;
  }

  if (!is_valid_id(in[0])) {
    return CodecError::InvalidArg;
  }
  id = static_cast<CtrlId>(in[0]);
  return CodecError::Ok;
}

} /* namespace mp */