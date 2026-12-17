#include "autons.hpp"
#include "comp.hpp"
#include "generated/ui.h"
#include "lemlib/chassis/chassis.hpp"
#include "lemlib/pose.hpp"
#include "liblvgl/lvgl.h"
#include "liblvgl/misc/lv_area.h"
#include "_lvgl_compat.h"
#include "main.h"
#include "ui/auton_ui.hpp"
#include "ui/logic/pid_tuner.hpp"
#include "ui/pid_ui.hpp"
#include "ui/ui.hpp"

namespace {
bool initialized =
    false; // Safeguard to prevent execution before ui initialization

void refresh() {
  if (!initialized)
    return; // End if before initialization or table is empty
  const double lift_pos =
      std::round(autons::cdegToInches(robot::lift_enc.get_position()) * 10000) /
      10000;
  const float field_pos_x =
      std::round(robot::chassis.getPose().x * 1000) / 1000;
  const float field_pos_y =
      std::round(robot::chassis.getPose().y * 1000) / 1000;
  const float field_pos_theta =
      std::round(robot::chassis.getPose().theta * 100) / 100;
  // Edit ui

  const std::string sensor_data_str = std::format(
      "Lift Position: {}\nField Location:\n   X: {}\n   Y: {}\n   Theta: {}\n",
      lift_pos, field_pos_x, field_pos_y, field_pos_theta);

  const char *sensor_data = sensor_data_str.c_str();
  lv_label_set_text(objects.sensors, sensor_data);
}
} // namespace

namespace sensors_ui {
void init() {
  if (!objects.sensors)
    return; // End if objects don't exist

  initialized = true;
  refresh();
}

void tick() {
  if (!initialized)
    return;

  refresh();
}

} // namespace sensors_ui
