#include "comp.hpp"
#include "lemlib/api.hpp" // IWYU pragma: keep

void robot::opcontrol() {
  // set assembly motors to lock position when not moving
  lift.set_brake_mode(pros::E_MOTOR_BRAKE_HOLD);

  bool claw_state = false;

  // controller
  // loop to continuously update motors
  while (true) {
    // Don't allow opcontrol during PID testing
    if (pid_tuner::serviceMotion()) {
      pros::delay(10);
      continue;
    }

    // get joystick positions
    int left_y = controller.get_analog(pros::E_CONTROLLER_ANALOG_LEFT_Y);
    int right_x = controller.get_analog(pros::E_CONTROLLER_ANALOG_RIGHT_X);
    // move the chassis with two-stick arcade drive
    chassis.arcade(left_y, right_x);
    // delay to save resources
    pros::delay(10);

    // lift control - R1/R2 for slow lift, left/right for fast lift, otherwise
    // stop (lock)
    const int lift_pos = robot::cdegToInches(lift_enc.get_position());
    if (controller.get_digital(pros::E_CONTROLLER_DIGITAL_R1) &&
        lift_pos < robot::cdegToInches(207000)) {
      lift.move(127);
    } else if (controller.get_digital(pros::E_CONTROLLER_DIGITAL_R2) &&
               lift_pos > robot::cdegToInches(200)) {
      lift.move(-127);
    } else if (controller.get_digital(pros::E_CONTROLLER_DIGITAL_LEFT) &&
               lift_pos < robot::cdegToInches(207000)) {
      lift.move(60);
    } else if (controller.get_digital(pros::E_CONTROLLER_DIGITAL_RIGHT) &&
               lift_pos > robot::cdegToInches(200)) {
      lift.move(-60);
    } else {
      lift.move_velocity(0);
    }

    if (controller.get_digital_new_press(pros::E_CONTROLLER_DIGITAL_L2)) {
      claw.set_value(!claw_state);
      claw_state = !claw_state;
    }
  }
}