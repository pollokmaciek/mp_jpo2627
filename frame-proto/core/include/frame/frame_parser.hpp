/**
 * @file frame_parser.hpp
 */
#pragma once

#include "message/ack_message.hpp"
#include "message/cmd_message.hpp"
#include "message/ctrl_message.hpp"
#include "message/data_message.hpp"
#include "message/message.hpp"
#include "frame_codec.hpp"

#include <variant>

namespace mp {

using AnyMessage = std::variant < std::monostate, CmdMessage,
      AckMessage, CtrlMessage, DataMessage>;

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
   * @brief Feeds one byte to the state machine (FSM).
   * @param byte (std::uint8_t)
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

  /**
   * @brief Decodes the payload of the message, used by FrameParser FSM.
   */
  CodecError decode(AnyMessage &out) const;

  struct RxData {
    std::uint8_t ver{0};
    std::uint8_t seq{0};
    std::uint8_t type{0};
    std::uint8_t len{0};
    std::array<std::uint8_t, FrameCodec::kMaxPayloadSize> payload{};
    std::uint16_t crc{0};
  };
  RxData m_rx{};
  State m_state{State::WaitSof0};
  std::size_t m_payload_idx{0};
  std::uint16_t m_crc{0xFFFFU};
};
} /* namespace mp */