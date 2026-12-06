#include "autons.hpp"
#include "comp.hpp"

void autons::allianceGoal() {
  using namespace robot;

  /**
   * Alliance goal score (5pt)
   * Start at -60, -59, 270
   * Preload with alliance color facing the claw
   * (such that yellow will be oriented downwards)
   */

  // set assembly motors to lock position when not moving
  liftEnc.reset_position();
  lift.set_brake_mode(pros::E_MOTOR_BRAKE_HOLD);

  // claw starts closed
  bool clawState = false;

  // reset the pose of the robot to the known starting position
  chassis.setPose(-61.75, -60.5, 90);

  // drive to -48, -59 backwards (heading is still 270 degrees) with speed limit
  // 70
  chassis.turnToPoint(-32, -48, 500, {.maxSpeed = 70});
  chassis.moveToPoint(-32, -48, 1000, {.maxSpeed = 70});

  chassis.turnToPoint(-45, -48, 1000, {.forwards= false, .maxSpeed = 70});
  chassis.moveToPoint(-45, -48, 1000, {.forwards = false, .maxSpeed = 70});

  int liftPosition = liftEnc.get_position();
  while (liftPosition > -32000 && liftPosition < 32000) {
    const int liftTravel = liftPosition < 0 ? -liftPosition : liftPosition;
    lift.move(liftTravel < 29000 ? 90 : 25);
    pros::delay(10);
    liftPosition = liftEnc.get_position();
  }
  lift.move(0);

  while (liftPosition > -29000 && liftPosition < 29000) {
    const int liftTravel = liftPosition < 0 ? -liftPosition : liftPosition;
    lift.move(liftTravel > 26000 ? -90 : 25);
    pros::delay(10);
    liftPosition = liftEnc.get_position();
  }
  lift.move(0);
  pros::delay(500);

  // turn towards, then drive to -48, -31.5 backwards (heading is still 270
  // degrees) with speed limit 70
  chassis.turnToPoint(-45, -28, 2000, {.maxSpeed = 100});
  chassis.moveToPoint(-45, -28, 2000, {.maxSpeed = 100});
  chassis.waitUntilDone();

  // score preload pin
  claw.set_value(!clawState);
  clawState = !clawState;

  // wait until the movement is done
  chassis.waitUntilDone();
}
