/**
 * @file cmd_message.cpp
 */
#include "message/message.cpp"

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
    return CodecError::InvalidLength;
  }

  out[0] = static_cast<std::uint8_t>(id);

  for (int i = 0; i < kCmdArgMaxLen; i++) {
    out[kCmdArgMaxLen - 1 - i] = arg.byte[i];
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

  for (int i = 0; i < kCmdArgMaxLen; i++) {
    arg.byte[arg.byte.size() - i] = in[++i];
  }

  return CodecError::Ok;
}
} /* namespace mp */
