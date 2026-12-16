#include "autons.hpp"
#include "comp.hpp"

void autons::motionTest() {
  using namespace robot;
  
  // set assembly motors to lock position when not moving
  lift.set_brake_mode(pros::E_MOTOR_BRAKE_HOLD);

  // claw starts closed
  bool claw_state = false;

  const int max_speed = 60;

  // reset the pose of the robot to the known starting position
  chassis.setPose(-60, -60, 90);

  chassis.turnToPoint(0, 0, 1000, {.maxSpeed = max_speed});
  chassis.waitUntilDone();
  chassis.moveToPoint(0, 0, 30000, {.maxSpeed = max_speed});

}
