/**
 * @file app.cpp
 */
#include "app.hpp"

namespace mp {

AppError App::init(const AppConfig &cfg) {
  if (m_q != nullptr) {
    return AppError::InvalidState;
  }

  m_parser.reset();
  m_diag = {};

  m_pool_a2m = &cfg.pool_a2m;
  m_pool_m2a = &cfg.pool_m2a;

  m_q = xQueueCreateStatic(kAppQueueLen, sizeof(AppCmd), m_q_storage.data(),
                           &m_q_cb);
  if (m_q == nullptr) {
    m_pool_a2m = nullptr;
    m_pool_m2a = nullptr;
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

void App::handle_cmd_message(const CmdMessage &m) {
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
}
void App::handle_ack_message(const AckMessage &m) {}

void App::handle_ctrl_message(const CtrlMessage &m) {
  switch (m.id) {
  case CtrlId::Ping: {
    break;
  }
  default:
    break;
  }
}

void App::handle_data_message(const DataMessage &m) {}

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

  AppCmd cmd{};

  while (1) {
    if (xQueueReceive(self->m_q, &cmd, portMAX_DELAY)) {
      self->handle_cmd(cmd);
    }
  }
}

} /* namespace mp */