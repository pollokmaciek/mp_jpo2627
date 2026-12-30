/**
 * @file frame_codec.cpp
 */
#include "frame/frame_codec.hpp"
#include "frame/crc16.hpp"

namespace mp {

EncodeResult FrameCodec::encode(const Message &msg,
                                std::span<std::uint8_t> out) {

  if (msg.serialized_size() > FrameCodec::kMaxPayloadSize) {
    return {CodecError::InvalidLength, 0};
  }
  const std::size_t total_len = FrameCodec::kOverHead + msg.serialized_size();
  if (out.size() < total_len) {
    return {CodecError::BufferTooSmall, 0};
  }

  out[0] = FrameCodec::kSof0;
  out[1] = FrameCodec::kSof1;
  out[2] = FrameCodec::kVersion;
  out[3] = msg.seq;
  out[4] = static_cast<std::uint8_t>(msg.type());
  out[5] = static_cast<std::uint8_t>(msg.serialized_size());

  const CodecError err = msg.serialize(
      out.subspan(FrameCodec::kHeaderSize, msg.serialized_size()));
  if (err != CodecError::Ok) {
    return {err, 0};
  }

  const std::uint16_t crc = crc16_ccitt(
      out.subspan(2U, (FrameCodec::kHeaderSize - 2U) + msg.serialized_size()));
  
  const std::size_t crc_offset = FrameCodec::kHeaderSize + msg.serialized_size();

  out[crc_offset] = static_cast<std::uint8_t>(crc & 0xFFU);
  out[crc_offset + 1U] = static_cast<std::uint8_t>((crc >> 8U) & 0xFFU);

  return {CodecError::Ok, total_len};
}
} /* namespace mp */