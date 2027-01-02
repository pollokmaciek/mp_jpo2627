/**
 * @file app.hpp
 */
#pragma once

#include "app_config.hpp"

#include "frame/frame_parser.hpp"
#include "message/cmd_message.hpp"
#include "message/ctrl_message.hpp"
#include "message/data_message.hpp"
#include "pool/i_pool.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

namespace mp {

constexpr std::size_t kAppTaskStack = (1024 * 8);
constexpr UBaseType_t kAppTaskPrio = 4;
constexpr BaseType_t kAppTaskCore = 0;

constexpr std::size_t kAppQueueLen = 8;

enum class AppError : std::uint8_t {
  Ok = 0,
  InvalidArg,
  InvalidState,
  Fail,
};

using AppTxCallback = bool (*)(void *ctx, std::uint8_t slot_id,
                               std::span<const std::uint8_t> frame);

struct AppConfig {
  // Pwm &pwm;
  IPool &pool_a2m;
  IPool &pool_m2a;
  AppTxCallback on_tx{nullptr};
  void *on_tx_ctx{nullptr};
};

struct AppDiag {
  std::uint32_t rx_frames{0};
  std::uint32_t tx_frames{0};
  std::uint32_t frame_errors{0};
  std::uint32_t pool_errors{0};
};

enum class AppCmdId : std::uint8_t {
  None = 0x00,
  ReadFrame = 0x01,
};

struct AppCmd {
  AppCmdId id{AppCmdId::None};
  std::uint8_t slot_id{0};
  std::span<const std::uint8_t> args{};
};

class App {
public:
  App() = default;
  ~App() = default;

  App(const App &) = delete;
  App &operator=(const App &) = delete;
  App(App &&) = delete;
  App &operator=(App &&) = delete;

  AppError init(const AppConfig &cfg);
  AppError start();

  static bool mock_on_tx_cb(void *ctx, std::uint8_t slot_id,
                            std::span<const std::uint8_t> frame);

  AppDiag diag() const { return m_diag; }

private:
  static void app_task(void *arg);

  void handle_cmd(const AppCmd &cmd);
  void write_frame(const Message &msg);

  void handle_cmd_message(const CmdMessage &m);
  void handle_ack_message(const AckMessage &m);
  void handle_ctrl_message(const CtrlMessage &m);
  void handle_data_message(const DataMessage &m);

  std::array<std::uint8_t, kAppQueueLen * sizeof(AppCmd)> m_q_storage{};
  StaticQueue_t m_q_cb{};
  QueueHandle_t m_q{nullptr};

  std::array<StackType_t, kAppTaskStack / sizeof(StackType_t)> m_task_stack{};
  StaticTask_t m_task_tcb{};
  TaskHandle_t m_task_h{nullptr};

  AppDiag m_diag{};

  // Pwm *m_pwm;
  IPool *m_pool_m2a{nullptr};
  IPool *m_pool_a2m{nullptr};
  AppTxCallback m_on_tx{nullptr};
  void *m_on_tx_ctx{nullptr};
  std::uint8_t m_tx_seq{0};

  FrameParser m_parser{};
  AnyMessage m_rx_msg{};
};
} /* namespace mp */