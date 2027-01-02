#include "app.hpp"
#include "mock.hpp"
#include "pwm.hpp"

#include "frame/frame_codec.hpp"
#include "pool/pool.hpp"

#include <array>
#include <cstddef>

static mp::App s_app;
static mp::Mock s_mock;
static std::array<mp::PwmChannel, 4> s_pwm_channels{};

static constexpr std::array<mp::PwmChannelConfig, 4> kPwmConfigs{{
    {.gpio_num = 18,
     .channel = 0,
     .timer = 0,
     .freq_hz = 5000,
     .resolution_bits = 8,
     .idle_high = false},
    {.gpio_num = 19,
     .channel = 1,
     .timer = 0,
     .freq_hz = 5000,
     .resolution_bits = 8,
     .idle_high = false},
    {.gpio_num = 25,
     .channel = 2,
     .timer = 0,
     .freq_hz = 5000,
     .resolution_bits = 8,
     .idle_high = false},
    {.gpio_num = 26,
     .channel = 3,
     .timer = 0,
     .freq_hz = 5000,
     .resolution_bits = 8,
     .idle_high = false},
}};

static mp::Pool<mp::FrameCodec::kMaxFrameSize, 8> s_pool_m2a;
static mp::Pool<32, 8> s_pool_a2m;

extern "C" void app_main(void) {

  for (std::size_t i = 0; i < s_pwm_channels.size(); i++) {
    if (s_pwm_channels[i].init(kPwmConfigs[i]) != mp::PwmError::Ok) {
      return;
    }
  }

  const mp::AppConfig app_cfg{
      .pool_a2m = s_pool_a2m,
      .pool_m2a = s_pool_m2a,
      .on_tx = &mp::Mock::app_on_tx_cb,
      .on_tx_ctx = &s_mock,
  };

  const mp::MockConfig mock_cfg{
      .pool_a2m = s_pool_a2m,
      .pool_m2a = s_pool_m2a,
      .on_tx = &mp::App::mock_on_tx_cb,
      .on_tx_ctx = &s_app,
  };

  s_app.init(app_cfg);
  s_mock.init(mock_cfg);
  s_app.start();
  s_mock.start();
}
