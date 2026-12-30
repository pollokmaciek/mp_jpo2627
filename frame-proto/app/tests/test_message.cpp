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
#include "message/ack_message.hpp"
#include "message/ctrl_message.hpp"
#include "message/data_message.hpp"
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

TEST(AckMessageTest, Serialize) {
  /* Arrange */
  const mp::AckMessage msg{7, 6, mp::AckId::Busy};
  std::array<std::uint8_t, 2> buf{};

  /* Act */
  const mp::CodecError err = msg.serialize(buf);

  /* Assert */
  EXPECT_EQ(err, mp::CodecError::Ok);
  EXPECT_EQ(buf[0], msg.ack_seq);
  EXPECT_EQ(buf[1], static_cast<std::uint8_t>(msg.id));
}

TEST(AckMessageTest, RoundTrip) {
  /* Arrange */
  const mp::AckMessage msg_tx {5, 6, mp::AckId::InvalidArg};
  std::array<std::uint8_t, 2> buf{};
  mp::AckMessage msg_rx {6};

  /* Act */
  const mp::CodecError err_rx = msg_tx.serialize(buf);
  const mp::CodecError err_tx = msg_rx.deserialize(buf);

  /* Assert */
  EXPECT_EQ(err_rx, mp::CodecError::Ok);
  EXPECT_EQ(err_tx, mp::CodecError::Ok);
  EXPECT_EQ(msg_rx.ack_seq, msg_tx.ack_seq);
  EXPECT_EQ(msg_rx.id, msg_tx.id);
}

TEST(AckMessageTest, Validation) {
  /* Arrange */
  const mp::AckMessage msg1{8, 9, mp::AckId::Ok};
  std::array<std::uint8_t, 1> buf1{};

  const std::array<std::uint8_t, 3> buf2{4, 3, 2};
  mp::AckMessage msg2{11};

  const std::array<std::uint8_t, 2> buf3 = {0xAA, 0x12};
  mp::AckMessage msg3 {12};

  /* Act */
  const mp::CodecError err1 = msg1.serialize(buf1);
  const mp::CodecError err2 = msg2.deserialize(buf2);
  const mp::CodecError err3 = msg3.deserialize(buf3);

  /* Assert */
  EXPECT_EQ(err1, mp::CodecError::BufferTooSmall);
  EXPECT_EQ(err2, mp::CodecError::InvalidLength);
  EXPECT_EQ(err3, mp::CodecError::InvalidArg);
}

TEST(MessageTest, Polymorphism) {

  auto check_via_base = [&](const mp::Message &msg,
                            mp::MessageType expected_type,
                            std::size_t expected_size) {
    std::array<std::uint8_t, 64> buf{};
    EXPECT_EQ(msg.type(), expected_type);
    EXPECT_EQ(msg.serialized_size(), expected_size);
    EXPECT_EQ(msg.serialize(buf), mp::CodecError::Ok);
  };

  const mp::CmdMessage cmd{1, mp::CmdId::Get, {.byte = {0x0A, 0x0B, 0x0C}}};
  const mp::AckMessage ack{2, 1, mp::AckId::Busy};

  check_via_base(cmd, mp::MessageType::Cmd, 4);
  check_via_base(ack, mp::MessageType::Ack, 2);
}

TEST(CtrlMessageTest, RoundTrip) {
  /* Arrange */
  const mp::CtrlMessage ctrltx{1, mp::CtrlId::Ping};
  std::array<std::uint8_t, 1> buf{};
  mp::CtrlMessage ctrlrx{2};

  /* Act */
  const mp::CodecError err1 = ctrltx.serialize(buf);
  const mp::CodecError err2 = ctrlrx.deserialize(buf);

  /* Assert */
  EXPECT_EQ(err1, mp::CodecError::Ok);
  EXPECT_EQ(err2, mp::CodecError::Ok);
  EXPECT_EQ(ctrlrx.id, ctrltx.id);
}

TEST(CtrlMessageTest, Validation) {
  /* Arrange */
  const std::array<std::uint8_t, 2> inv_len = {0x01, 0x02};
  const std::array<std::uint8_t, 1> inv_arg = {0xA1};
  mp::CtrlMessage ctrl {7, mp::CtrlId::Pong};

  /* Act */
  const mp::CodecError err1 = ctrl.deserialize(inv_len);
  const mp::CodecError err2 = ctrl.deserialize(inv_arg);

  /* Assert */
  EXPECT_EQ(err1, mp::CodecError::InvalidLength);
  EXPECT_EQ(err2, mp::CodecError::InvalidArg);
}

TEST(DataMessage, RoundTrip) {
  /* Arrange */
  const std::array<std::uint8_t, 4> datatx = {
      0x01, 0x02, 0x03, 0xAA};
  const mp::DataMessage msgtx{1, datatx};

  std::array<std::uint8_t, 4> buf{};
  mp::DataMessage msgrx{2};

  /* Act */
  const mp::CodecError errtx = msgtx.serialize(buf);
  const mp::CodecError errrx = msgrx.deserialize(buf);

  /* Assert */
  EXPECT_EQ(errtx, mp::CodecError::Ok);
  EXPECT_EQ(errrx, mp::CodecError::Ok);
  EXPECT_EQ(msgrx.serialized_size(), datatx.size());
  EXPECT_TRUE(std::ranges::equal(msgrx.payload(), datatx));
}

TEST(DataMessage, Validation) {
  /* Arrange */
  const std::array<std::uint8_t, mp::DataMessage::kMaxDataLen> data1 = {0xAA,
                                                                        0xBB};
  const mp::DataMessage mtx {1, data1};
  std::array<std::uint8_t, mp::DataMessage::kMaxDataLen - 1> buf_too_small{};
  std::array<std::uint8_t, mp::DataMessage::kMaxDataLen> buf_just_right{};
  const std::array<std::uint8_t, mp::DataMessage::kMaxDataLen + 1>
      buf_too_big{};

  mp::DataMessage mrx{2};

  /* Act */
  const mp::CodecError err_ts = mtx.serialize(buf_too_small);
  const mp::CodecError err_jr1 = mtx.serialize(buf_just_right);
  const mp::CodecError err_tb = mrx.deserialize(buf_too_big);
  const mp::CodecError err_jr2 = mrx.deserialize(buf_just_right);

  /* Assert */
  EXPECT_EQ(err_jr1, mp::CodecError::Ok);
  EXPECT_EQ(err_jr2, mp::CodecError::Ok);
  EXPECT_EQ(err_ts, mp::CodecError::BufferTooSmall);
  EXPECT_EQ(err_tb, mp::CodecError::InvalidLength);
  EXPECT_EQ(mrx.serialized_size(), mtx.payload().size());
  EXPECT_TRUE(std::ranges::equal(mrx.payload(), data1));
}