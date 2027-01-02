/**
 * @file app.cpp
 */
#include "app.hpp"
#include "frame/frame_codec.hpp"
#include "message/ack_message.hpp"
#include "message/ctrl_message.hpp"
#include "message/message.hpp"
#include "pool/i_pool.hpp"

namespace mp {

AppError App::init(const AppConfig &cfg) {
  if (m_q != nullptr) {
    return AppError::InvalidState;
  }

  m_parser.reset();
  m_diag = {};

  m_pool_a2m = &cfg.pool_a2m;
  m_pool_m2a = &cfg.pool_m2a;
  m_on_tx = cfg.on_tx;
  m_on_tx_ctx = cfg.on_tx_ctx;

  m_q = xQueueCreateStatic(kAppQueueLen, sizeof(AppCmd), m_q_storage.data(),
                           &m_q_cb);
  if (m_q == nullptr) {
    m_pool_a2m = nullptr;
    m_pool_m2a = nullptr;
    m_on_tx = nullptr;
    m_on_tx_ctx = nullptr;
    return AppError::Fail;
  }

  return AppError::Ok;
}

AppError App::start() {
  if (m_q == nullptr || m_pool_a2m == nullptr || m_pool_m2a == nullptr) {
    return AppError::InvalidState;
  }
  if (m_task_h != nullptr) {
    return AppError::Ok;
  }

  m_task_h = xTaskCreateStaticPinnedToCore(
      &App::app_task, "app_task", m_task_stack.size(), this, kAppTaskPrio,
      m_task_stack.data(), &m_task_tcb, kAppTaskCore);

  if (m_task_h == nullptr) {
    return AppError::Fail;
  }
  return AppError::Ok;
}

bool App::mock_on_tx_cb(void *ctx, std::uint8_t slot_id,
                        std::span<const std::uint8_t> frame) {
  auto *self = static_cast<App *>(ctx);
  if (self == nullptr || self->m_q == nullptr) {
    return false;
  }

  const AppCmd cmd{
      .id = AppCmdId::ReadFrame,
      .slot_id = slot_id,
      .args = frame,
  };
  return xQueueSend(self->m_q, &cmd, 0) == pdTRUE;
}

void App::write_frame(const Message &msg) {
  if (m_pool_a2m == nullptr || m_on_tx == nullptr) {
    return;
  }

  PoolSlot slot{};
  const PoolError pool_err = m_pool_a2m->acquire(slot);
  if (pool_err != PoolError::Ok) {
    m_diag.pool_errors++;
    APP_LOGE("slot acquire failed=%u", static_cast<unsigned>(pool_err));
    return;
  }

  const EncodeResult enc = FrameCodec::encode(msg, slot.data);
  if (enc.error != CodecError::Ok) {
    m_diag.frame_errors++;
    APP_LOGE("encode failed=%u", static_cast<unsigned>(enc.error));
    if (m_pool_a2m->release(slot.id) != PoolError::Ok) {
      m_diag.pool_errors++;
    }
    return;
  }

  const bool sent =
      m_on_tx(m_on_tx_ctx, slot.id, slot.data.first(enc.bytes_written));
  if (!sent) {
    m_diag.pool_errors++;
    if (m_pool_a2m->release(slot.id) != PoolError::Ok) {
      m_diag.pool_errors++;
    }
    return;
  }
  m_diag.tx_frames++;
}

void App::handle_cmd_message(const CmdMessage &m) {
  APP_LOGI("cmd message recv=%u", static_cast<unsigned>(m.id));
  switch (m.id) {
  case CmdId::Set: {
    break;
  }
  case CmdId::Get: {
    break;
  }
  case CmdId::Reset: {
    break;
  }
  }

  const AckMessage ack{m_tx_seq++, m.seq, AckId::Ok};
  write_frame(ack);
}

void App::handle_ack_message(const AckMessage &m) {
  APP_LOGI("ack message recv=%u", static_cast<unsigned>(m.id));
}

void App::handle_ctrl_message(const CtrlMessage &m) {
  APP_LOGI("ctrl message recv=%u", static_cast<unsigned>(m.id));
  switch (m.id) {
  case CtrlId::Ping: {
    const CtrlMessage ctrl{m_tx_seq++, CtrlId::Pong};
    write_frame(ctrl);
    break;
  }
  default:
    break;
  }
}

void App::handle_data_message(const DataMessage &m) {
  APP_LOGI("data message recv");
}

void App::handle_cmd(const AppCmd &cmd) {
  switch (cmd.id) {
  case AppCmdId::None:
    break;
  case AppCmdId::ReadFrame: {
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

    const PoolError release_err = m_pool_m2a->release(cmd.slot_id);
    if (release_err != PoolError::Ok) {
      m_diag.pool_errors++;
    }
    break;
  }
  }
}

void App::app_task(void *arg) {
  auto *self = static_cast<App *>(arg);
  if (!self) {
    vTaskDelete(nullptr);
    return;
  }

  APP_LOGI("task started");
  AppCmd cmd{};

  while (1) {
    if (xQueueReceive(self->m_q, &cmd, portMAX_DELAY)) {
      self->handle_cmd(cmd);
    }
  }
}

} /* namespace mp */