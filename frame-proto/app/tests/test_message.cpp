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