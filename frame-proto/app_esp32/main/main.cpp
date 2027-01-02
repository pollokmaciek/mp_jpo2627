#include "app.hpp"
#include "mock.hpp"

#include "frame/frame_codec.hpp"
#include "pool/pool.hpp"

static mp::App s_app;
static mp::Mock s_mock;

static mp::Pool<mp::FrameCodec::kMaxFrameSize, 8> s_pool_m2a;
static mp::Pool<32, 8> s_pool_a2m;

extern "C" void app_main(void) {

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
