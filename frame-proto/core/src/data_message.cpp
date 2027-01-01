/**
 * @file data_message.cpp
 */
#include "message/data_message.hpp"
#include "message/message.hpp"

namespace mp {

CodecError DataMessage::serialize(std::span<std::uint8_t> out) const {
  if (out.size() < serialized_size()) {
    return CodecError::BufferTooSmall;
  }
  std::ranges::copy(m_payload, out.begin());
  
  return CodecError::Ok;
}

CodecError DataMessage::deserialize(std::span<const std::uint8_t> in) {
  if (in.size() > DataMessage::kMaxDataLen) {
    return CodecError::InvalidLength;
  }
  m_len = in.size();
  if (m_len > 0) {
    std::ranges::copy(in, m_payload.begin());
  }
  return CodecError::Ok;
}

} /* namespace mp */