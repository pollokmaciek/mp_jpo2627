/**
 * @file mock.hpp
 */
#pragma once

#include "mock_config.hpp"

#include "frame/frame_parser.hpp"
#include "message/ack_message.hpp"
#include "message/cmd_message.hpp"
#include "message/ctrl_message.hpp"
#include "message/data_message.hpp"
#include "pool/i_pool.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

namespace mp {

constexpr std::size_t kMockTaskStack = (1024U * 8);
constexpr UBaseType_t kMockTaskPrio = 3;
constexpr BaseType_t kMockTaskCore = 0;

constexpr std::size_t kMockQueueLen = 12;
constexpr std::uint32_t kMockTxPeriodMs = 1000U;

enum class MockError : std::uint8_t {
  Ok = 0x00,
  InvalidArg,
  InvalidState,
  QueueFull,
  Fail,
};

enum class MockCmdId : std::uint8_t {
  None = 0x00,
  ReadFrame = 0x01,
  WriteFrame = 0x02,
};

struct MockCmd {
  MockCmdId id{MockCmdId::None};
  std::uint8_t slot_id{0};
  std::span<const std::uint8_t> args{};
};

struct MockDiag {
  std::uint32_t rx_frames{0};
  std::uint32_t tx_frames{0};
  std::uint32_t frame_errors{0};
  std::uint32_t pool_errors{0};
};

using MockTxCallback = bool (*)(void *ctx, std::uint8_t slot_id,
                                std::span<const std::uint8_t> frame);

struct MockConfig {
  IPool &pool_a2m;
  IPool &pool_m2a;
  MockTxCallback on_tx{nullptr};
  void *on_tx_ctx{nullptr};
};

class Mock {
public:
  Mock() = default;
  ~Mock() = default;

  Mock(const Mock &) = delete;
  Mock &operator=(const Mock &) = delete;
  Mock(Mock &&) = delete;
  Mock &operator=(Mock &&) = delete;

  MockError init(const MockConfig &cfg);
  MockError start();

  static bool app_on_tx_cb(void *ctx, std::uint8_t slot_id,
                           std::span<const std::uint8_t> frame);

  MockDiag diag() const { return m_diag; }

private:
  static void mock_task(void *arg);

  void handle_cmd(const MockCmd &cmd);
  void handle_read_frame(const MockCmd &cmd);
  void handle_write_frame();

  void handle_cmd_message(const CmdMessage &m);
  void handle_ack_message(const AckMessage &m);
  void handle_ctrl_message(const CtrlMessage &m);
  void handle_data_message(const DataMessage &m);

  std::array<std::uint8_t, kMockQueueLen * sizeof(MockCmd)> m_q_storage{};
  StaticQueue_t m_q_cb{};
  QueueHandle_t m_q{nullptr};

  std::array<StackType_t, kMockTaskStack / sizeof(StackType_t)> m_task_stack{};
  StaticTask_t m_task_tcb{};
  TaskHandle_t m_task_h{nullptr};

  IPool *m_pool_m2a{nullptr};
  IPool *m_pool_a2m{nullptr};
  MockTxCallback m_on_tx{nullptr};
  void *m_on_tx_ctx{nullptr};

  AnyMessage m_rx_msg{};
  FrameParser m_parser{};

  MockDiag m_diag{};
  std::uint8_t m_tx_idx{0};

  static void write_timer_cb(TimerHandle_t timer);

  StaticTimer_t m_timer_cb{};
  TimerHandle_t m_timer_h{nullptr};
};
} /* namespace mp */