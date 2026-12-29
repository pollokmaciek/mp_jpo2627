/**
 * @file cmd_message.cpp
 */
#include "message/cmd_message.hpp"

namespace mp {

constexpr bool is_valid_id(std::uint8_t raw) {
  switch (static_cast<CmdId>(raw)) {
  case CmdId::Set:
  case CmdId::Get:
  case CmdId::Reset:
    return true;
  }
  return false;
}

CodecError CmdMessage::serialize(std::span<std::uint8_t> out) const {
  if (out.size() < serialized_size()) {
    return CodecError::BufferTooSmall;
  }

  out[0] = static_cast<std::uint8_t>(id);

  for (std::size_t i = 0; i < kCmdArgMaxLen; i++) {
    out[i + 1] = arg.byte[i];
  }

  return CodecError::Ok;
}

CodecError CmdMessage::deserialize(std::span<const std::uint8_t> in) {
  if (in.size() != serialized_size()) {
    return CodecError::InvalidLength;
  }

  std::uint8_t raw = in[0];
  if (!is_valid_id(raw)) {
    return CodecError::InvalidArg;
  }

  id = static_cast<CmdId>(in[0]);

  for (std::size_t i = 0; i < kCmdArgMaxLen; i++) {
    arg.byte[i] = in[i + 1];
  }

  return CodecError::Ok;
}
} /* namespace mp */
