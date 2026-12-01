#include "comp.hpp"
#include "lemlib/api.hpp" // IWYU pragma: keep
#include "pid_tuner.hpp"

void robot::opcontrol() {
  // reset lift and wrist to 0 degrees
  liftEnc.reset_position();
  wrist.tare_position();
  // set assembly motors to lock position when not moving
  lift.set_brake_mode(pros::E_MOTOR_BRAKE_HOLD);
  wrist.set_brake_mode(pros::E_MOTOR_BRAKE_HOLD);

  bool clawFwd = false;
  bool clawRev = false;
  // Nonblocking version of the existing goal-height macro.
  bool goalHeightActive = false;
  uint32_t goalHeightStarted = 0;

  // controller
  // loop to continuously update motors
  while (true) {
    // Don't allow opcontrol during PID testing
    if (pid_tuner::serviceMotion()) {
      clawFwd = clawRev = false;
      goalHeightActive = false;
      pros::delay(10);
      continue;
    }
    
    // get joystick positions
    int leftY = controller.get_analog(pros::E_CONTROLLER_ANALOG_LEFT_Y);
    int rightX = controller.get_analog(pros::E_CONTROLLER_ANALOG_RIGHT_X);
    // move the chassis with curvature drive
    chassis.arcade(leftY, rightX);
    // delay to save resources
    pros::delay(10);

    // intake control - L1 for intake, L2 for outtake, otherwise stop (no lock)
    if (controller.get_digital(pros::E_CONTROLLER_DIGITAL_L1)) {
      intake.move(85);
    } else if (controller.get_digital(pros::E_CONTROLLER_DIGITAL_L2)) {
      intake.move(-85);
    } else {
      intake.move(0);
    }

    // Preserve manual lift controls; the goal-height macro no longer blocks
    // the driver loop, so cancellation and PID test requests stay responsive.
    const bool r1 = controller.get_digital(pros::E_CONTROLLER_DIGITAL_R1);
    const bool r2 = controller.get_digital(pros::E_CONTROLLER_DIGITAL_R2);
    const bool left = controller.get_digital(pros::E_CONTROLLER_DIGITAL_LEFT);
    const bool right = controller.get_digital(pros::E_CONTROLLER_DIGITAL_RIGHT);
    if (controller.get_digital_new_press(pros::E_CONTROLLER_DIGITAL_X)) {
      goalHeightActive = !goalHeightActive;
      goalHeightStarted = pros::millis();
    }
    if (r1 || r2 || left || right) goalHeightActive = false;
    const auto liftPosition = liftEnc.get_position();
    if (goalHeightActive && (pros::millis() - goalHeightStarted >= 2000 ||
        liftPosition < 0 || liftPosition > 200000 ||
        (liftPosition >= 16800 && liftPosition <= 17200))) {
      goalHeightActive = false;
    }
    if (r1 && liftPosition < 200000) lift.move(60);
    else if (r2 && liftPosition > 200) lift.move(-60);
    else if (left && liftPosition < 200000) lift.move(127);
    else if (right && liftPosition > 200) lift.move(-127);
    else if (goalHeightActive) lift.move(liftPosition < 17000 ? 60 : -60);
    else lift.move_velocity(0);

    // double toggle for claw control - A for forward, B for reverse, otherwise
    // stop (no lock) (it's janky!)
    if (controller.get_digital_new_press(pros::E_CONTROLLER_DIGITAL_A)) {
      if (!clawFwd and !clawRev) {
        clawFwd = true;
      } else {
        clawFwd = false;
        clawRev = false;
      }
    } else if (controller.get_digital_new_press(pros::E_CONTROLLER_DIGITAL_B)) {
      if (!clawFwd and !clawRev) {
        clawRev = true;
      } else {
        clawFwd = false;
        clawRev = false;
      }
    }

    // move the claw based on the toggle state
    if (clawFwd) {
      claw.move(127);
    } else if (clawRev) {
      claw.move(-127);
    } else {
      claw.move(0);
    }

    // wrist control - up for forward, down for reverse, otherwise stop (lock)
    if (controller.get_digital(pros::E_CONTROLLER_DIGITAL_UP)) {
      wrist.move(60);
    } else if (controller.get_digital(pros::E_CONTROLLER_DIGITAL_DOWN)) {
      wrist.move(-60);
    } else {
      wrist.move_velocity(0);
    }

  }
}
