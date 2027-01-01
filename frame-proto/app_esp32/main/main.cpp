#include "app.hpp"
#include "pool.hpp"

#include "frame/frame_codec.hpp"

static mp::App s_app;
static mp::Pool<mp::FrameCodec::kMaxFrameSize, 8> s_pool_m2a;
static mp::Pool<32, 8> s_pool_a2m;

static int init_app() {
  const mp::AppConfig cfg{};

  if (s_app.init(cfg) != mp::AppError::Ok) {
    return -1;
  }
  return 0;
}

extern "C" void app_main(void) {
  if (init_app() != 0) {
    return;
  }

  if (s_app.start() != mp::AppError::Ok) {
    return;
  }
}
