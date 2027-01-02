/**
 * @file mock.cpp
 */
#include "mock.hpp"

#include "frame/frame_codec.hpp"

namespace mp {

namespace {

const CmdMessage kCmd1{1, CmdId::Set, {.byte = {0xAA, 0xBB, 0xCC}}};
const CmdMessage kCmd2{2, CmdId::Get, {.byte = {0x11, 0x22, 0x33}}};

const CtrlMessage kCtrl1{3, CtrlId::Ping};

constexpr auto kMessage = std::to_array<const Message *>({
    &kCmd1,
    &kCmd2,
    &kCtrl1,
});

} /* namespace */

void Mock::write_timer_cb(TimerHandle_t timer) {
  if (timer == nullptr) {
    return;
  }

  auto *self = static_cast<Mock *>(pvTimerGetTimerID(timer));
  if (self == nullptr || self->m_q == nullptr) {
    return;
  }

  const MockCmd cmd{
      .id = MockCmdId::WriteFrame,
  };
  (void)xQueueSend(self->m_q, &cmd, 0);
}

MockError Mock::init(const MockConfig &cfg) {
  if (m_q != nullptr) {
    return MockError::InvalidState;
  }

  m_parser.reset();
  m_diag = {};

  m_pool_a2m = &cfg.pool_a2m;
  m_pool_m2a = &cfg.pool_m2a;
  m_on_tx = cfg.on_tx;
  m_on_tx_ctx = cfg.on_tx_ctx;

  m_q = xQueueCreateStatic(kMockQueueLen, sizeof(MockCmd), m_q_storage.data(),
                           &m_q_cb);

  if (m_q == nullptr) {
    m_pool_a2m = nullptr;
    m_pool_m2a = nullptr;
    m_on_tx = nullptr;
    m_on_tx_ctx = nullptr;
    return MockError::Fail;
  }

  const TickType_t period_ticks = pdMS_TO_TICKS(kMockTxPeriodMs);
  if (period_ticks == 0) {
    vQueueDelete(m_q);
    m_q = nullptr;
    m_pool_a2m = nullptr;
    m_pool_m2a = nullptr;
    m_on_tx = nullptr;
    m_on_tx_ctx = nullptr;
    return MockError::InvalidArg;
  }

  m_timer_h = xTimerCreateStatic("mock_tx_timer", period_ticks, pdTRUE, this,
                                 &Mock::write_timer_cb, &m_timer_cb);
  if (m_timer_h == nullptr) {
    vQueueDelete(m_q);
    m_q = nullptr;
    m_pool_a2m = nullptr;
    m_pool_m2a = nullptr;
    m_on_tx = nullptr;
    m_on_tx_ctx = nullptr;
    return MockError::Fail;
  }

  return MockError::Ok;
}

MockError Mock::start() {
  if (m_q == nullptr || m_pool_a2m == nullptr || m_pool_m2a == nullptr ||
      m_timer_h == nullptr) {
    return MockError::InvalidState;
  }
  if (m_task_h != nullptr) {
    return MockError::Ok;
  }

  m_task_h = xTaskCreateStaticPinnedToCore(
      &Mock::mock_task, "mock_task", m_task_stack.size(), this, kMockTaskPrio,
      m_task_stack.data(), &m_task_tcb, kMockTaskCore);

  if (m_task_h == nullptr) {
    return MockError::Fail;
  }

  if (xTimerStart(m_timer_h, pdMS_TO_TICKS(50)) != pdPASS) {
    return MockError::Fail;
  }

  return MockError::Ok;
}

bool Mock::app_on_tx_cb(void *ctx, std::uint8_t slot_id,
                        std::span<const std::uint8_t> frame) {
  auto *self = static_cast<Mock *>(ctx);
  if (self == nullptr || self->m_q == nullptr) {
    return false;
  }

  const MockCmd cmd{
      .id = MockCmdId::ReadFrame,
      .slot_id = slot_id,
      .args = frame,
  };
  return xQueueSend(self->m_q, &cmd, 0) == pdTRUE;
}

void Mock::handle_cmd_message(const CmdMessage &m) {
  MOCK_LOGI("cmd message recv=%u", static_cast<unsigned>(m.id));
}

void Mock::handle_ack_message(const AckMessage &m) {
  MOCK_LOGI("ack message recv id=%u, ack_seq=%u", static_cast<unsigned>(m.id),
            static_cast<unsigned>(m.ack_seq));
}

void Mock::handle_ctrl_message(const CtrlMessage &m) {
  MOCK_LOGI("ctrl message recv=%u", static_cast<unsigned>(m.id));
}

void Mock::handle_data_message(const DataMessage &m) {
  MOCK_LOGI("data message recv");
}

void Mock::handle_read_frame(const MockCmd &cmd) {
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

  const PoolError release_err = m_pool_a2m->release(cmd.slot_id);
  if (release_err != PoolError::Ok) {
    m_diag.pool_errors++;
  }
}

void Mock::handle_write_frame() {
  if (m_pool_m2a == nullptr || m_on_tx == nullptr) {
    return;
  }

  PoolSlot slot{};
  const PoolError pool_err = m_pool_m2a->acquire(slot);
  if (pool_err != PoolError::Ok) {
    m_diag.pool_errors++;
    MOCK_LOGE("slot acquire failed=%u", static_cast<unsigned>(pool_err));
    return;
  }

  const Message *msg = kMessage[m_tx_idx];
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

  MOCK_LOGI("task started");
  MockCmd cmd{};

  while (1) {
    if (xQueueReceive(self->m_q, &cmd, portMAX_DELAY)) {
      self->handle_cmd(cmd);
    }
  }
}

} /* namespace mp */