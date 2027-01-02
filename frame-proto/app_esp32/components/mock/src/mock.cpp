/**
 * @file mock.cpp
 */
#include "mock.hpp"

#include "frame/frame_codec.hpp"
#include "message/ack_message.hpp"
#include "message/cmd_message.hpp"
#include "message/ctrl_message.hpp"
#include "message/data_message.hpp"

namespace mp {

namespace {

constexpr CmdMessage kCmd1{1, CmdId::Set, {.byte = {0xAA, 0xBB, 0xCC}}};
constexpr CmdMessage kCmd1{1, CmdId::Get, {.byte = {0x11, 0x22, 0x33}}};

constexpr CtrlMessage kCtrl1{2, CtrlId::Ping};

constexpr auto kMessage = std::to_array<const Message *>({
    &kCmd1,
    &kCmd2,
    &kCtrl1,
});

} /* namespace */

void handle_cmd_message(const CmdMessage &m) {}

void handle_ack_message(const AckMessage &m);
void handle_ctrl_message(const CtrlMessage &m);
void handle_data_message(const DataMessage &m);

void Mock::handle_read_frame(const MockCmd *cmd) {
  ParseStatusInfo ret{};
  for (const std::uint8_t byte : cmd.args) {
    ret = m_parser.feed(byte, m_rx_msg);

    if (ret.status == ParseStatus::FrameReady) {
      m_diag.rx_frames++;
      if (auto *rx_cmd = std::get_if<CmdMessage>(&m_rx_msg)) {
        handle_cmd_message(*rx_cmd);
      } else if (auto *rx_ack = std::get_if<AckMessage>(&m_rx_msg)) {
        handle_ack_message(*rx_ack);
      } else if (auto *rx_ctrl = std::get_if<CtrlMessage>(&m_rx_msg)) {
        handle_ctrl_message(*rx_ctrl);
      } else if (auto *rx_data = std::get_if<DataMessage>(&m_rx_msg)) {
        handle_data_message(*rx_data);
      }
    } else if (ret.status == ParseStatus::Error) {
      m_diag.frame_errors++;
    }
  }
}

void Mock::handle_write_frame() {
  if (m_pool_m2a == nullptr || m_on_tx == nullptr) {
    return;
  }

  PoolSlot slot{};
  const PoolError pool_err = acquire(slot);
  if (pool_err != PoolError::ok) {
    MOCK_LOGE("slot acquire failed=%u", static_cast<unsigned>(pool_err));
    return;
  }

  const Message *msg = kMessage;
  const EncodeResult enc = FrameCodec::encode(*msg, slot.data);
  if (enc.error != CodecError::Ok) {
    m_diag.frame_errors++;
    MOCK_LOGE("encode failed=%u", static_cast<unsigned>(enc.error));
    if (m_pool_m2a->release(slot.id) != PoolError::Ok) {
      m_diag.pool_errors++;
    }
    return;
  }

  const bool sent =
      m_on_tx(m_on_tx_ctx, slot.id, slot.data.first(enc.bytes_written));
  if (!sent) {
    m_diag.pool_errors++;
    if (m_pool_m2a->release(slot.id) != PoolError::Ok) {
      m_diag.pool_errors++;
    }
    return;
  }
  m_diag.tx_frames++;
  m_tx_idx = (m_tx_idx + 1U) % kMessage.size();
}

void Mock::handle_cmd(const MockCmd &cmd) {
  switch (cmd.id) {
  case MockCmdId::None:
    break;
  case MockCmdId::ReadFrame: {
    handle_read_frame(cmd);
    break;
  }
  case MockCmdId::WriteFrame: {
    handle_write_frame();
    break;
  }
  }
}

void Mock::mock_task(void *arg) {
  auto *self = static_cast<Mock *>(arg);
  if (!self) {
    vTaskDelete(nullptr);
    return;
  }

  MockCmd cmd{};

  while (1) {
    if (xQueueReceive(self->m_q, &cmd, portMAX_DELAY)) {
      self->handle_cmd(cmd);
    }
  }
}

} /* namespace mp */