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
#include "message/ctrl_message.hpp"
#include "message/data_message.hpp"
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

TEST(FrameTest, RoundTrip) {
  /* Arrange */
  const mp::CmdMessage cmd_tx{6, mp::CmdId::Reset, {.byte = {0, 1, 2}}};
  std::array<std::uint8_t, mp::FrameCodec::kMaxFrameSize> buf_tx{};

  mp::FrameParser parser;
  mp::AnyMessage msg_rx;
  mp::ParseStatusInfo ret{};
  std::uint8_t cnt{0};

  /* Act */
  const mp::EncodeResult enc_tx = mp::FrameCodec::encode(cmd_tx, buf_tx);

  for (std::size_t i = 0; i < enc_tx.bytes_written; i++) {
    ret = parser.feed(buf_tx[i], msg_rx);
    if (ret.status == mp::ParseStatus::FrameReady) {
      if (auto *cmd_rx = std::get_if<mp::CmdMessage>(&msg_rx)) {
        EXPECT_EQ(cmd_rx->type(), cmd_tx.type());
        EXPECT_TRUE(std::ranges::equal(cmd_rx->arg.byte, cmd_tx.arg.byte));
        cnt = 1;
      } else if (auto *ack_rx = std::get_if<mp::AckMessage>(&msg_rx)) {
        cnt = 2;
      } else {
        cnt = 3;
      }
    }
  }

  /* Assert */
  EXPECT_EQ(enc_tx.error, mp::CodecError::Ok);
  EXPECT_EQ(ret.status, mp::ParseStatus::FrameReady);
  EXPECT_EQ(cnt, 1);
}

TEST(FrameTest, GluedFramesReceived) {
  /* Arrange */
  const mp::CmdArg cmdargtx = {.byte = {0xAA, 0xBB, 0xCC}};
  const mp::CmdMessage cmdtx{1, mp::CmdId::Get, cmdargtx};
  const mp::AckMessage acktx{2, 3, mp::AckId::Busy};

  std::array<std::uint8_t, 2 * mp::FrameCodec::kMaxFrameSize> buf{};

  mp::FrameParser parser;
  mp::ParseStatusInfo ret{};
  mp::AnyMessage msgrx;

  std::uint8_t cnt{0};

  /* Act */
  const mp::EncodeResult enc1 = mp::FrameCodec::encode(cmdtx, buf);
  const mp::EncodeResult enc2 =
      mp::FrameCodec::encode(acktx, std::span{buf}.subspan(enc1.bytes_written));

  const std::size_t total_written = enc1.bytes_written + enc2.bytes_written;

  for (std::size_t i = 0; i < total_written; i++) {
    ret = parser.feed(buf[i], msgrx);
    if (ret.status == mp::ParseStatus::FrameReady) {

      if (auto *cmdrx = std::get_if<mp::CmdMessage>(&msgrx)) {
        EXPECT_EQ(cmdrx->type(), cmdtx.type());
        EXPECT_EQ(cmdrx->seq, cmdtx.seq);
        EXPECT_EQ(cmdrx->id, cmdtx.id);
        EXPECT_TRUE(std::ranges::equal(cmdrx->arg.byte, cmdtx.arg.byte));
        cnt++;
      } else if (auto *ackrx = std::get_if<mp::AckMessage>(&msgrx)) {
        EXPECT_EQ(ackrx->type(), acktx.type());
        EXPECT_EQ(ackrx->seq, acktx.seq);
        EXPECT_EQ(ackrx->id, acktx.id);
        EXPECT_EQ(ackrx->ack_seq, acktx.ack_seq);
        cnt++;
      } else {
        ADD_FAILURE();
      }
    }
  }
  /* Assert */
  EXPECT_EQ(enc1.error, mp::CodecError::Ok);
  EXPECT_EQ(enc2.error, mp::CodecError::Ok);
  EXPECT_EQ(cnt, 2);
}

TEST(FrameTest, GluedFramesWithNoise) {
  /* Arrange */
  const mp::CmdArg cmdargtx = {.byte = {0xAA, 0xBB, 0xCC}};
  const mp::CmdMessage cmdtx{1, mp::CmdId::Get, cmdargtx};
  const mp::AckMessage acktx{2, 3, mp::AckId::Busy};

  std::array<std::uint8_t, 9> noise = {
      mp::FrameCodec::kSof0, 0xAB, mp::FrameCodec::kSof0,
      3, 4, 5, 6, 7, 8};
  std::array<std::uint8_t, 2 * mp::FrameCodec::kMaxFrameSize + noise.size()> buf{};
  
  mp::FrameParser parser;
  mp::ParseStatusInfo ret{};
  mp::AnyMessage msgrx;

  std::uint8_t cnt{0};
  std::size_t current_offset{0};

  /* Act */
  const mp::EncodeResult enc1 = mp::FrameCodec::encode(cmdtx, buf);
  current_offset += enc1.bytes_written;

  std::ranges::copy(noise, std::span{buf}.subspan(current_offset).begin());
  current_offset += noise.size();

  const mp::EncodeResult enc2 =
      mp::FrameCodec::encode(acktx, std::span{buf}.subspan(current_offset));
  const std::size_t total_written = current_offset + enc2.bytes_written;

  for (std::size_t i = 0; i < total_written; i++) {
    ret = parser.feed(buf[i], msgrx);
    if (ret.status == mp::ParseStatus::FrameReady) {

      if (auto *cmdrx = std::get_if<mp::CmdMessage>(&msgrx)) {
        EXPECT_EQ(cmdrx->type(), cmdtx.type());
        EXPECT_EQ(cmdrx->seq, cmdtx.seq);
        EXPECT_EQ(cmdrx->id, cmdtx.id);
        EXPECT_TRUE(std::ranges::equal(cmdrx->arg.byte, cmdtx.arg.byte));
        cnt++;
      } else if (auto *ackrx = std::get_if<mp::AckMessage>(&msgrx)) {
        EXPECT_EQ(ackrx->type(), acktx.type());
        EXPECT_EQ(ackrx->seq, acktx.seq);
        EXPECT_EQ(ackrx->id, acktx.id);
        EXPECT_EQ(ackrx->ack_seq, acktx.ack_seq);
        cnt++;
      } else {
        ADD_FAILURE();
      }
    }
  }
  /* Assert */
  EXPECT_EQ(enc1.error, mp::CodecError::Ok);
  EXPECT_EQ(enc2.error, mp::CodecError::Ok);
  EXPECT_EQ(cnt, 2);
}

TEST(FrameTest, ParserFsmValidation) {
  /* Arrange */
  const mp::AckMessage acktx{0x1A, 0x19, mp::AckId::Ok};
  
  const std::array<std::uint8_t, 3> inv_ver = {
      mp::FrameCodec::kSof0,
      mp::FrameCodec::kSof1,
      0x02,
  };

  std::array<std::uint8_t, 2 * mp::FrameCodec::kMaxFrameSize + inv_ver.size()> buf{};
  std::size_t offset{0};

  mp::FrameParser parser;
  mp::AnyMessage msgrx;
  mp::ParseStatusInfo ret{};

  std::uint8_t ack_cnt{0};
  std::uint8_t crc_err_cnt{0};
  std::uint8_t arg_err_cnt{0};

  /* Act */
  const mp::EncodeResult enc1 = mp::FrameCodec::encode(acktx, buf);
  buf[6]++; // for invalid CRC
  offset += enc1.bytes_written;
  std::ranges::copy(inv_ver, std::span{buf}.subspan(offset).begin());
  offset += inv_ver.size();

  const mp::EncodeResult enc2 =
      mp::FrameCodec::encode(acktx, std::span{buf}.subspan(offset));

  const std::size_t total_written = offset + enc2.bytes_written;

  for (std::size_t i = 0; i < total_written; i++) {
    ret = parser.feed(buf[i], msgrx);

    if (ret.status == mp::ParseStatus::FrameReady) {
      if (auto *ackrx = std::get_if<mp::AckMessage>(&msgrx)) {
        EXPECT_EQ(ackrx->type(), acktx.type());
        EXPECT_EQ(ackrx->seq, acktx.seq);
        EXPECT_EQ(ackrx->id, acktx.id);
        EXPECT_EQ(ackrx->ack_seq, acktx.ack_seq);
        ack_cnt++;
      } else {
        ADD_FAILURE(); 
      }
    } else if (ret.status == mp::ParseStatus::Error) {
      if (ret.error == mp::CodecError::InvalidArg) {
        arg_err_cnt++;  
      } 
      if (ret.error == mp::CodecError::InvalidCrc) {
        crc_err_cnt++;
      }
    }
  }

  /* Assert */
  EXPECT_EQ(enc1.error, mp::CodecError::Ok);
  EXPECT_EQ(enc2.error, mp::CodecError::Ok);
  EXPECT_EQ(ack_cnt, 1);
  EXPECT_EQ(crc_err_cnt, 1);
  EXPECT_EQ(arg_err_cnt, 1);
}

TEST(FrameTest, CtrlCmdFraming) {
  /* Arrange */
  const mp::CtrlMessage ctrltx {7, mp::CtrlId::Pong};
  std::array<std::uint8_t, mp::FrameCodec::kMaxFrameSize> buf{};

  mp::FrameParser parser;
  mp::ParseStatusInfo ret{};
  mp::AnyMessage msgrx;

  std::uint8_t cnt{0};

  /* Act */
  mp::EncodeResult enc = mp::FrameCodec::encode(ctrltx, buf);
  const std::size_t total_written = enc.bytes_written;

  for (std::size_t i = 0; i < total_written; i++) {
    ret = parser.feed(buf[i], msgrx);
    if (ret.status == mp::ParseStatus::FrameReady) {
      if (auto *ctrlrx = std::get_if<mp::CtrlMessage>(&msgrx)) {
        EXPECT_EQ(ctrlrx->id, ctrltx.id);
        EXPECT_EQ(ctrlrx->seq, ctrltx.seq);
        cnt++;
      } else {
        ADD_FAILURE();
      }
    }
  }

  /* Assert */
  EXPECT_EQ(enc.error, mp::CodecError::Ok);
  EXPECT_EQ(cnt, 1);
}

TEST(FrameTest, DataMessageFraming) {
  /* Arrange */
  const std::array<std::uint8_t, mp::DataMessage::kMaxDataLen> dtx = {0x01, 0xAA, 0xBB};
  const mp::DataMessage mtx{0xAA, dtx};

  std::array<std::uint8_t, mp::FrameCodec::kMaxFrameSize> buf{};
  mp::FrameParser parser;
  mp::AnyMessage mrx{};
  mp::ParseStatusInfo ret{};
  std::uint8_t cnt{0};

  /* Act */
  mp::EncodeResult enc = mp::FrameCodec::encode(mtx, buf);
  const std::size_t total_written = enc.bytes_written;

  for (std::size_t i = 0; i < total_written; i++) {
    ret = parser.feed(buf[i], mrx);

    if (ret.status == mp::ParseStatus::FrameReady) {
      if (auto *datarx = std::get_if<mp::DataMessage>(&mrx)) {
        EXPECT_EQ(datarx->seq, mtx.seq);
        EXPECT_EQ(datarx->serialized_size(), mtx.serialized_size());
        EXPECT_TRUE(std::ranges::equal(datarx->payload(), dtx));
        cnt++;
      } else {
        ADD_FAILURE();
      }
    }
  }
  /* Assert */
  EXPECT_EQ(enc.error, mp::CodecError::Ok);
  EXPECT_EQ(cnt, 1);
}