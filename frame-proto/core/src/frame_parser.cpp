/**
 * @file frame_parser.cpp
 */
#include "frame/frame_parser.hpp"
#include "message/message.hpp"

#include <span>
#include <utility>

namespace mp {
namespace {

} /* namespace */

ParseStatusInfo FrameParser::feed(std::uint8_t byte, AnyMessage &out) {
  switch (m_state) {
  case State::WaitSof0:
  case State::WaitSof1:
  case State::Version:
  case State::Seq:
  case State::Type:
  case State::Length:
  case State::Payload:
  case State::CrcHi:
  case State::CrcLo:
  default:
    break;
  }
  return {ParseStatus::InProgress, CodecError::Ok};
}

} /* namespace mp */