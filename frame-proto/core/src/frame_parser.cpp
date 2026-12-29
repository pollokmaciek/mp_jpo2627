/**
 * @file frame_parser.cpp
 */
#include "frame/frame_parser.hpp"
#include "frame/frame_codec.hpp"
#include "frame/crc16.hpp"
#include "message/message.hpp"

#include <span>
#include <utility>

namespace mp {

namespace {

} /* namespace */

void FrameParser::reset() {
  m_rx = {};
  m_state = State::WaitSof0;
  m_crc = kCrc16Init;
  m_payload_idx = 0;
}

ParseStatusInfo FrameParser::feed(std::uint8_t byte, AnyMessage &out) {
  switch (m_state) {
  case State::WaitSof0: {
    if (byte == FrameCodec::kSof0) {
      m_state = State::WaitSof1;
    }
    break;
  }
  case State::WaitSof1: {
    if (byte == FrameCodec::kSof1) {
      m_state = State::Version;
    } else if (byte != FrameCodec::kSof0) {
      m_state = State::WaitSof0;
    }
    break;
  }
  case State::Version: {
    if (byte != FrameCodec::kVersion) {
      reset();
      return {ParseStatus::Error, CodecError::InvalidArg};
    }
    m_rx.ver = byte;
    m_crc = crc16_ccitt_update(m_crc, byte);
    m_state = State::Seq;
    break;
  }
  case State::Seq: {
    m_rx.seq = byte;
    m_crc = crc16_ccitt_update(m_crc, byte);
    m_state = State::Type;
    break;
  }
  case State::Type: {
    m_rx.type = byte;
    m_crc = crc16_ccitt_update(m_crc, byte);
    m_state = State::Length;
    break;
  }
  case State::Length: {
    if (byte > FrameCodec::kMaxPayloadSize) {
      reset();
      return {ParseStatus::Error, CodecError::InvalidLength};
    }
    m_rx.len = byte;
    m_payload_idx = 0;
    m_crc = crc16_ccitt_update(m_crc, byte);
    m_state = (m_rx.len == 0U) ? State::CrcLo : State::Payload;
    break;
  }
  case State::Payload: {
    m_rx.payload[m_payload_idx++] = byte;
    m_crc = crc16_ccitt_update(m_crc, byte);
    if (m_payload_idx >= static_cast<std::size_t>(m_rx.len)) {
      m_state = State::CrcLo;
    }
    break;
  }
  case State::CrcLo: {
    m_rx.crc = byte;
    m_state = State::CrcHi;
    break;
  }
  case State::CrcHi: {
    m_rx.crc = static_cast<std::uint16_t>(m_rx.crc | (static_cast<std::uint8_t>(byte) << 8U));

    if (m_rx.crc != m_crc) {
      reset();
      return {ParseStatus::Error, CodecError::InvalidCrc};
    }

    const CodecError err = decode(out);
    reset();
    if (err != CodecError::Ok) {
      return {ParseStatus::Error, err};
    }
    return {ParseStatus::FrameReady, CodecError::Ok};
  } 
  default:
    break;
  }
  return {ParseStatus::InProgress, CodecError::Ok};
}

CodecError FrameParser::decode(AnyMessage &out) const {
  return CodecError::Ok;
}

} /* namespace mp */