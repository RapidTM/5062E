#include "ui/ui.hpp"
#include "generated/ui.h"
#include "liblvgl/core/lv_obj.h"
#include "liblvgl/core/lv_obj_style_gen.h"
#include "liblvgl/lvgl.h"
#include "liblvgl/misc/lv_area.h"
#include "_lvgl_compat.h"
#include "main.h"
#include "ui/auton_ui.hpp"
#include "ui/home_ui.hpp"
#include "ui/logic/pid_tuner.hpp"
#include "ui/pid_ui.hpp"
#include "ui/sensors_ui.hpp"

namespace ui {
static void tick(lv_timer_t *) {
  ui_tick();
  pid_ui::tick();
  auton_ui::tick();
  sensors_ui::tick();
}
void init() {
  ui_init();
  home_ui::init();
  pid_tuner::init();
  pid_ui::init();
  auton_ui::init();
  sensors_ui::init();
  lv_timer_create(tick, 20, nullptr);
}
} // namespace ui
