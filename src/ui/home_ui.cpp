#include "comp.hpp"
#include "generated/actions.h"
#include "generated/screens.h"
#include "ui/auton_ui.hpp"
#include "ui/home_ui.hpp"
#include "ui/logic/auton_selector.hpp"
#include <string>

namespace {
bool initialized =
    false; // Safeguard to prevent execution before ui initialization
} // namespace

namespace home_ui {
void init() {
  initialized = true;
}
} // namespace sensors_ui

extern "C" {
void action_home_toggle_claw(lv_event_t *) {
  if (!initialized)
    return;
  robot::claw.set_value(!robot::claw_state);
  robot::claw_state = !robot::claw_state;
}

}