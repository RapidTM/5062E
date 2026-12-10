#include "main.h"
#include "comp.hpp"
#include "lemlib/api.hpp" // IWYU pragma: keep
#include "ui/logic/auton_selector.hpp"
#include "ui/logic/pid_tuner.hpp"
#include "ui/ui.hpp"
#include <atomic>

/**
 * Initializes PROS and LemLib objects. This occurs as soon as the program is
 * started.
 *
 * All other competition modes are blocked by initialize; it is recommended
 * to keep execution time for this mode under a few seconds.
 *
 * You must call any robot object (like chassis) in the "robot" namespace.
 * Use either 'robot::' or the function 'namespace robot {}'
 * around any usages.
 */

void initialize() {
  // Declared in 'init.cpp'
  robot::init();
  robot::lift_enc.reset_position();
  auton_selector::initAutonIndex();
      // Declared in 'generated/ui.cpp'
      ui::init();
}

/**
 * Runs while the robot is disabled
 */
void disabled() { pid_tuner::abortMotionTest(); }

/**
 * Runs after initialize if the robot is connected to field control
 */
void competition_initialize() { pid_tuner::abortMotionTest(); }

/**
 * Runs during auto
 */
void autonomous() {
  pid_tuner::abortMotionTest();
  robot::auton();
}

/**
 * Runs in driver control
 */
void opcontrol() {
  pid_tuner::abortMotionTest();
  pid_tuner::beginDriverControl();
  // Declared in 'opcontrol.cpp'
  robot::opcontrol();
}
