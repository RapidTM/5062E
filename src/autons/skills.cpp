#include "autons.hpp"
#include "comp.hpp"

void autons::skills() {
  using namespace robot;

  /**
   * Skills challenge (23pt)
   * Start at -61.6, -50, 270 degrees
   * Preload with alliance color oreinted up
   */

  // set assembly motors to lock position when not moving
  lift.set_brake_mode(pros::E_MOTOR_BRAKE_HOLD);

  // claw starts closed
  bool claw_state = false;

  // reset the pose of the robot to the known starting position
  chassis.setPose(-60.6, -50, 270);


  //phase 1: score preload in alliance goal

  // turn towards, then drive to -40, -50 backwards with speed limit 70
  // (push ground pins out of the way)
  chassis.turnToPoint(-40, -50, 500, {.forwards = false, .maxSpeed = 70});
  chassis.moveToPoint(-40, -50, 1000, {.forwards = false, .maxSpeed = 70});

  // turn towards, then drive to -47, -30.5 forwards with speed limit 70
  // (drive to alliance goal)
  chassis.turnToPoint(-47, -30.5, 500, {.maxSpeed = 70});
  chassis.moveToPoint(-47, -30.5, 1000, {.maxSpeed = 70});

  // generic lift function - just above alliance goal
  while (lift_enc.get_position() < 18000) {
    lift.move(lift_enc.get_position() < 14000 ? 90 : 25);
    pros::delay(10);
  }
  lift.move(0);

  // wait for the chassis to finish moving before scoring
  chassis.waitUntilDone();

  // score preload pin
  claw.set_value(!claw_state);
  claw_state = !claw_state;


  // phase 2: matchload

  // turn towards, then drive to -47, -57 backwards with speed limit 70
  // (drive right in front of matchloader)
  chassis.turnToPoint(-47, -57, 500, {.forwards = false, .maxSpeed = 70});
  chassis.moveToPoint(-47, -57, 1000, {.forwards = false, .maxSpeed = 70});

  // lower the lift to the base position
  while (lift_enc.get_position() < -500 || lift_enc.get_position() > 500) {
    const int lift_travel = lift_enc.get_position() < 0 ? -lift_enc.get_position() : lift_enc.get_position();
    lift.move(lift_travel > 2000 ? -90 : -25);
    pros::delay(10);
  }
  lift.move(0);

  // turn towards, then drive to -62.5, -57 forwards with speed limit 70
  // (drive into matchloader)
  chassis.turnToPoint(-62.5, -57, 500, {.maxSpeed = 70});
  chassis.moveToPoint(-62.5, -57, 1000, {.maxSpeed = 70});

  // wait for the chassis to finish moving before picking up the matchload
  chassis.waitUntilDone();
  pros::delay(100);

  // grab the matchload
  claw.set_value(!claw_state);
  claw_state = !claw_state;


  // phase 3: score matchload in alliance goal

  // turn towards, then drive to -47, -57 backwards with speed limit 70
  // (back out of matchloader)
  chassis.turnToPoint(-47, -57, 500, {.forwards = false, .maxSpeed = 70});
  chassis.moveToPoint(-47, -57, 1000, {.forwards = false, .maxSpeed = 70});

  // turn towards, then drive to -47, -30.5 forwards with speed limit 70
  // (drive to alliance goal)
  chassis.turnToPoint(-47, -30.5, 500, {.maxSpeed = 70});
  chassis.moveToPoint(-47, -30.5, 1000, {.maxSpeed = 70});

  // generic lift function - one pinnacle up
  while (lift_enc.get_position() > -32000 && lift_enc.get_position() < 32000) {
    const int lift_travel = lift_enc.get_position() < 0 ? -lift_enc.get_position() : lift_enc.get_position();
    lift.move(lift_travel < 29000 ? 90 : 25);
    pros::delay(10);
  }
  lift.move(0);

  // wait for the chassis to finish moving before scoring
  chassis.waitUntilDone();

  // score matchload pinnacle
  claw.set_value(!claw_state);
  claw_state = !claw_state;


  //phase 4: repeat matchload sequence
  //4.1: grab matchload

  // turn towards, then drive to -47, -57 backwards with speed limit 70
  // (back out of alliance goal)
  chassis.turnToPoint(-47, -57, 500, {.forwards = false, .maxSpeed = 70});
  chassis.moveToPoint(-47, -57, 1000, {.forwards = false, .maxSpeed = 70});

  // lower the lift back to its starting position (action will be done while moving)
  while (lift_enc.get_position() < -500 || lift_enc.get_position() > 500) {
    const int lift_travel = lift_enc.get_position() < 0 ? -lift_enc.get_position() : lift_enc.get_position();
    lift.move(lift_travel > 2000 ? -90 : -25);
    pros::delay(10);
  }
  lift.move(0);

  // turn towards, then drive to -62.5, -57 forwards with speed limit 70
  // (drive into matchloader)
  chassis.turnToPoint(-62.5, -57, 500, {.maxSpeed = 70});
  chassis.moveToPoint(-62.5, -57, 1000, {.maxSpeed = 70});

  // wait for the chassis to finish moving before picking up the matchload
  chassis.waitUntilDone();
  pros::delay(100);

  // grab the matchload
  claw.set_value(!claw_state);
  claw_state = !claw_state;

  //4.2: score matchload

  // turn towards, then drive to -47, -57 backwards with speed limit 70
  // (back out of matchloader)
  chassis.turnToPoint(-47, -57, 500, {.forwards = false, .maxSpeed = 70});
  chassis.moveToPoint(-47, -57, 1000, {.forwards = false, .maxSpeed = 70});

  // turn towards, then drive to -47, -30.5 forwards with speed limit 70
  // (drive to alliance goal)
  chassis.turnToPoint(-47, -30.5, 500, {.maxSpeed = 70});
  chassis.moveToPoint(-47, -30.5, 1000, {.maxSpeed = 70});

  // generic lift function - two pinnacles up
  while (lift_enc.get_position() > -55000 && lift_enc.get_position() < 55000) {
    const int lift_travel = lift_enc.get_position() < 0 ? -lift_enc.get_position() : lift_enc.get_position();
    lift.move(lift_travel < 53000 ? 90 : 25);
    pros::delay(10);
  }
  lift.move(0);

  // wait for the chassis to finish moving before scoring
  chassis.waitUntilDone();

  // score matchload pinnacle
  claw.set_value(!claw_state);
  claw_state = !claw_state; 
}
