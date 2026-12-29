/**
 * @file test_frame.cpp
 */
#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

#include <gtest/gtest.h>

#include "message/cmd_message.hpp"
#include "message/ack_message.hpp"
#include "message/message.hpp"

#include "frame/frame_codec.hpp"
#include "frame/frame_parser.hpp"
#include "frame/crc16.hpp"

TEST(Crc16Test, Crc16ReferenceVector) {
  /* Arrange */
  constexpr std::array<std::uint8_t, 9> kData{'1', '2', '3', '4', '5',
                                              '6', '7', '8', '9'};

  /* Act */
  static_assert(mp::crc16_ccitt(kData) == 0x29B1U);

  /* Assert */
  EXPECT_EQ(mp::crc16_ccitt(kData), 0x29B1U);
}

TEST(FrameCodecTest, Encode) {
  /* Arrange & Act */
  auto check_via_base = [&](const mp::Message &msg, mp::MessageType expected_type) {
    std::array<std::uint8_t, mp::FrameCodec::kMaxFrameSize> buf{};
    mp::EncodeResult enc = mp::FrameCodec::encode(msg, buf);

    EXPECT_EQ(enc.error, mp::CodecError::Ok);
    EXPECT_EQ(buf[0], mp::FrameCodec::kSof0);
    EXPECT_EQ(buf[1], mp::FrameCodec::kSof1);
    EXPECT_EQ(buf[2], mp::FrameCodec::kVersion);
    EXPECT_EQ(buf[3], msg.seq);
    EXPECT_EQ(buf[4], static_cast<std::uint8_t>(expected_type));
    EXPECT_EQ(buf[5], static_cast<std::uint8_t>(msg.serialized_size()));
  };

  const mp::CmdMessage cmd{0xAA, mp::CmdId::Set, {.byte{0x11, 0x12, 0x13}}};
  const mp::AckMessage ack{0xBB, 0xAA, mp::AckId::Failed};

  /* Assert */
  check_via_base(cmd, mp::MessageType::Cmd);
  check_via_base(ack, mp::MessageType::Ack);
}

TEST(FrameCodecTest, Validation) {
  /* Arrange */
  mp::CmdMessage cmd{2, mp::CmdId::Get, {.byte = {}}};
  std::array<std::uint8_t, 5> buf_too_small{};
  std::array<std::uint8_t, mp::FrameCodec::kMaxFrameSize> buf{};
  
  /* Act */
  mp::EncodeResult enc_too_small = mp::FrameCodec::encode(cmd, buf_too_small);
  mp::EncodeResult enc = mp::FrameCodec::encode(cmd, buf);

  /* Assert */
  EXPECT_EQ(enc_too_small.error, mp::CodecError::BufferTooSmall);
  EXPECT_EQ(enc_too_small.bytes_written, 0);
  EXPECT_EQ(enc.error, mp::CodecError::Ok);
  EXPECT_EQ(enc.bytes_written, mp::FrameCodec::kOverHead + cmd.serialized_size());
}