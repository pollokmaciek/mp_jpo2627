/**
 * @file frame_parser.hpp
 */
#pragma once

#include "message/ack_message.hpp"
#include "message/cmd_message.hpp"
#include "message/message.hpp"
#include <variant>

namespace mp {

using AnyMessage = std::variant<std::monostate, CmdMessage, AckMessage>;

enum class ParseStatus : std::uint8_t {
  InProgress = 0,
  FrameReady,
  Error,
};

struct ParseStatusInfo {
  ParseStatus status{ParseStatus::InProgress};
  CodecError error{CodecError::Ok};
};

class FrameParser {
public:
  void reset();

  /**
   * @brief Feeds one byte of received data to the state machine (FSM)
   * @param byte One byte of data.
   * @param out Output message decoded by the parser.
   */
  ParseStatusInfo feed(std::uint8_t byte, AnyMessage& out);

private:
  enum class State : std::uint8_t {
    WaitSof0 = 0,
    WaitSof1,
    Version,
    Seq,
    Type,
    Length,
    Payload,
    CrcLo,
    CrcHi,
  };

  CodecError decode(AnyMessage &out) const;

  State m_state{State::WaitSof0};
};
} /* namespace mp */