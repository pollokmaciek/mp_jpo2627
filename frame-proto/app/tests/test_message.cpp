/**
 * @file test_message.cpp
 */
#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

#include <gtest/gtest.h>

#include "message/cmd_message.hpp"
#include "message/message.hpp"

TEST(CmdMessageTest, SerializeBytes) {
  /* Arrange */
  const mp::CmdArg arg1 = {
      .byte = {0x12, 0x34, 0x45},
  };
  const mp::CmdMessage msg1 = mp::CmdMessage::set_cmd(1, arg1);
  std::array<std::uint8_t, 4> buf1{};

  /* Act */
  const mp::CodecError err1 = msg1.serialize(buf1);

  /* Assert */
  EXPECT_EQ(err1, mp::CodecError::Ok);
  EXPECT_EQ(buf1[0], static_cast<std::uint8_t>(msg1.id));
  EXPECT_EQ(buf1[1], msg1.arg.byte[0]);
  EXPECT_EQ(buf1[2], msg1.arg.byte[1]);
  EXPECT_EQ(buf1[3], msg1.arg.byte[2]);
}

TEST(CmdMessageTest, RoundTrip) {
  /* Arrange */
  const std::array<std::uint8_t, mp::kCmdArgMaxLen> args = {0xAA, 0xBB, 0xCC};
  const mp::CmdArg arg_rx = {
      .byte = args,
  };
  const mp::CmdMessage msg_rx(7, mp::CmdId::Get, arg_rx);
  mp::CmdMessage msg_tx(8);
  std::array<std::uint8_t, mp::kCmdArgMaxLen + 1> buf{};

  /* Act */
  const mp::CodecError err_rx = msg_rx.serialize(buf);
  const mp::CodecError err_tx = msg_tx.deserialize(buf);

  /* Assert */
  EXPECT_EQ(err_rx, mp::CodecError::Ok);
  EXPECT_EQ(err_tx, mp::CodecError::Ok);
  EXPECT_EQ(msg_tx.id, msg_rx.id);
  EXPECT_TRUE(std::ranges::equal(msg_tx.arg.byte, args));
  EXPECT_TRUE(std::ranges::equal(msg_tx.arg.byte, msg_rx.arg.byte));
}

TEST(CmdMessageTest, Validation) {
  /* Arrange */
  const mp::CmdMessage msg1{7, mp::CmdId::Reset, {.byte = {0, 1, 2}}};
  std::array<std::uint8_t, mp::kCmdArgMaxLen> buf1{};

  mp::CmdMessage msg2(8);
  std::array<std::uint8_t, mp::kCmdArgMaxLen> buf2{};

  mp::CmdMessage msg3(9);
  const std::array<std::uint8_t, mp::kCmdArgMaxLen + 1> buf3 = {0xAA, 0xBB,
                                                                0xCC, 0xDD};
  /* Act */
  const mp::CodecError err1 = msg1.serialize(buf1);
  const mp::CodecError err2 = msg2.deserialize(buf2);
  const mp::CodecError err3 = msg3.deserialize(buf3);

  /* Assert */
  EXPECT_EQ(err1, mp::CodecError::BufferTooSmall);
  EXPECT_EQ(err2, mp::CodecError::InvalidLength);
  EXPECT_EQ(err3, mp::CodecError::InvalidArg);
}