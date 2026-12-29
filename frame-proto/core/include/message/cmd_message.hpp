/**
 * @file cmd_message.hpp
 */
#pragma once

#include "message.hpp"

#include <cstdint>
#include <cstddef>
#include <span>
#include <array>

namespace mp {

constexpr std::size_t kCmdArgMaxLen = 3;

enum class CmdId : std::uint8_t {
  Set = 0x01,
  Get = 0x02,
  Reset = 0x03,
};

struct CmdArg {
  std::array<std::uint8_t, kCmdArgMaxLen> byte{};
};

class CmdMessage final : public Message {
public:
  CmdId id{};
  CmdArg arg{};

  CmdMessage(std::uint8_t seq_n) : Message(seq_n) {}
  CmdMessage(std::uint8_t seq_n, CmdId cid) : Message(seq_n), id(cid) {}
  CmdMessage(std::uint8_t seq_n, CmdId cid, CmdArg carg)
      : Message(seq_n), id(cid), arg(carg) {}

  static CmdMessage set_cmd(std::uint8_t seq_n, const CmdArg &carg) {
    return CmdMessage(seq_n, CmdId::Set, carg);
  }
  static CmdMessage get_cmd(std::uint8_t seq_n, const CmdArg &carg) {
    return CmdMessage(seq_n, CmdId::Get, carg);
  }
  static CmdMessage reset_cmd(std::uint8_t seq_n, const CmdArg &carg) {
    return CmdMessage(seq_n, CmdId::Reset, carg);
  }

  MessageType type() const override { return MessageType::Cmd; }
  std::size_t serialized_size() const override { return 1 + kCmdArgMaxLen; }

  CodecError serialize(std::span<std::uint8_t> out) const override;
  CodecError deserialize(std::span<const std::uint8_t> in) override;
};
} /* namespace mp */