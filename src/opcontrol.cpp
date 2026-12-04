#include "comp.hpp"
#include "lemlib/api.hpp" // IWYU pragma: keep

void robot::opcontrol() {
  // reset lift and wrist to 0 degrees
  liftEnc.reset_position();
  // set assembly motors to lock position when not moving
  lift.set_brake_mode(pros::E_MOTOR_BRAKE_HOLD);

  bool clawState = false;

  // controller
  // loop to continuously update motors
  while (true) {
    // Don't allow opcontrol during PID testing
    if (pid_tuner::serviceMotion()) {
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


    // lift control - R1/R2 for slow lift, left/right for fast lift, otherwise
    // stop (lock)
    if (controller.get_digital(pros::E_CONTROLLER_DIGITAL_R1) /* and
        liftEnc.get_position() < 200000*/) {
      lift.move(60);
    } else if (controller.get_digital(pros::E_CONTROLLER_DIGITAL_R2) /* and
               liftEnc.get_position() > 200*/) {
      lift.move(-60);
    } else if (controller.get_digital(pros::E_CONTROLLER_DIGITAL_LEFT) and
               liftEnc.get_position() < 200000) {
      lift.move(127);
    } else if (controller.get_digital(pros::E_CONTROLLER_DIGITAL_RIGHT) and
               liftEnc.get_position() > 200) {
      lift.move(-127);
    } else {
      lift.move_velocity(0);
    }

    if (controller.get_digital_new_press(pros::E_CONTROLLER_DIGITAL_L2)) {
      claw.set_value(!clawState);
      clawState = !clawState;
    }

    // goal height macro - X button for goal height 17000 (in centidegrees)
    /*if (controller.get_digital_new_press(pros::E_CONTROLLER_DIGITAL_X)) {
      while (liftEnc.get_position() < 17000) {
        lift.move(90);
        // pros::delay(200);
        // wrist.move_absolute(0, 127);
      }
      while (liftEnc.get_position() > 17000) {
        lift.move(-90);
        // pros::delay(200);
        // wrist.move_absolute(0, 127);
      }
    }*/
  }
}