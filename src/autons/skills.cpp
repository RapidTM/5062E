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
  const int max_speed = 127;

  // reset the pose of the robot to the known starting position
  chassis.setPose(-60.6, -50, 270);

  // phase 1: score preload in alliance goal

  // turn towards, then drive to -40, -50 backwards with speed limit 70
  // (push ground pins out of the way)
  chassis.turnToPoint(-40, -50, 500, {.forwards = false, .maxSpeed = max_speed});
  chassis.moveToPoint(-40, -50, 1000, {.forwards = false, .maxSpeed = max_speed});

  // turn towards, then drive to -47, -30.5 forwards with speed limit 70
  // (drive to alliance goal)
  chassis.turnToPoint(-48, -30.5, 1000, {.maxSpeed = max_speed});
  chassis.moveToPoint(-48, -30.5, 1000, {.maxSpeed = max_speed});

  // Move up: generic lift function - just above alliance goal
  int lift_pos = lift_enc.get_position();
  while (lift_pos < autons::inchesToCdeg(5.5)) {
    lift.move(lift_pos < autons::inchesToCdeg(4.5) ? 100 : 25);
    pros::delay(40);
    lift_pos = lift_enc.get_position();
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
  chassis.turnToPoint(-48, -57, 1000, {.forwards = false, .maxSpeed = max_speed});
  chassis.moveToPoint(-48, -57, 1000, {.forwards = false, .maxSpeed = max_speed});

  pros::delay(250);
  
  // Move down: lower the lift to the base position
  lift_pos = lift_enc.get_position();
  while (lift_pos > autons::inchesToCdeg(2)) {
    lift.move(lift_pos > autons::inchesToCdeg(2.5) ? -100 : -25);
    pros::delay(40);
    lift_pos = lift_enc.get_position();
  }
  lift.move(0);

  // turn towards, then drive to -62.5, -57 forwards with speed limit 70
  // (drive into matchloader)
  chassis.turnToPoint(-61.5, -57, 1000, {.maxSpeed = max_speed});
  chassis.moveToPoint(-61.5, -57, 1000, {.maxSpeed = max_speed});

  // wait for the chassis to finish moving before picking up the matchload
  chassis.waitUntilDone();
  pros::delay(100);

  // grab the matchload
  claw.set_value(!claw_state);
  claw_state = !claw_state;

  // phase 3: score matchload in alliance goal

  // turn towards, then drive to -47, -57 backwards with speed limit 70
  // (back out of matchloader)
  chassis.turnToPoint(-48, -57, 1000, {.forwards = false, .maxSpeed = max_speed});
  chassis.moveToPoint(-48, -57, 1000, {.forwards = false, .maxSpeed = max_speed});

  // turn towards, then drive to -47, -30.5 forwards with speed limit 70
  // (drive to alliance goal)
  chassis.turnToPoint(-48, -30.5, 1000, {.maxSpeed = max_speed});
  chassis.moveToPoint(-48, -30.5, 1000, {.maxSpeed = max_speed});

  // Move up: generic lift function - one pinnacle up
  lift_pos = lift_enc.get_position();
  while (lift_pos < autons::inchesToCdeg(10)) {
    lift.move(lift_pos < autons::inchesToCdeg(9) ? 100 : 25);
    pros::delay(40);
    lift_pos = lift_enc.get_position();
  }
  lift.move(0);

  // wait for the chassis to finish moving before scoring
  chassis.waitUntilDone();

  // score matchload pinnacle
  claw.set_value(!claw_state);
  claw_state = !claw_state;

  // phase 4: repeat matchload sequence
  // 4.1: grab matchload

  // turn towards, then drive to -47, -57 backwards with speed limit 70
  // (back out of alliance goal)
  chassis.turnToPoint(-48, -57, 1000, {.forwards = false, .maxSpeed = max_speed});
  chassis.moveToPoint(-48, -57, 1000, {.forwards = false, .maxSpeed = max_speed});

  // Move down: lower the lift back to its starting position (action will be
  // done while moving)
  pros::delay(250);
  lift_pos = lift_enc.get_position();
  while (lift_pos > autons::inchesToCdeg(2)) {
    lift.move(lift_pos > autons::inchesToCdeg(2.5) ? -100 : -25);
    pros::delay(40);
    lift_pos = lift_enc.get_position();
  }
  lift.move(0);

  // turn towards, then drive to -62.5, -57 forwards with speed limit 70
  // (drive into matchloader)
  chassis.turnToPoint(-61, -57, 1000, {.maxSpeed = max_speed});
  chassis.moveToPoint(-61, -57, 1000, {.maxSpeed = max_speed});

  // wait for the chassis to finish moving before picking up the matchload
  chassis.waitUntilDone();
  pros::delay(100);

  // grab the matchload
  claw.set_value(!claw_state);
  claw_state = !claw_state;

  // 4.2: score matchload

  // turn towards, then drive to -47, -57 backwards with speed limit 70
  // (back out of matchloader)
  chassis.turnToPoint(-48, -57, 1000, {.forwards = false, .maxSpeed = max_speed});
  chassis.moveToPoint(-48, -57, 1000, {.forwards = false, .maxSpeed = max_speed});

  // turn towards, then drive to -47, -30.5 forwards with speed limit 70
  // (drive to alliance goal)
  chassis.turnToPoint(-48, -30.5, 1000, {.maxSpeed = max_speed});
  chassis.moveToPoint(-48, -30.5, 1000, {.maxSpeed = max_speed});

  // Move up: generic lift function - two pinnacles up
  while (lift_pos < autons::inchesToCdeg(18)) {
    lift.move(lift_pos < autons::inchesToCdeg(17) ? 100 : 25);
    pros::delay(40);
    lift_pos = lift_enc.get_position();
  }
  lift.move(0);

  // wait for the chassis to finish moving before scoring
  chassis.waitUntilDone();
 
  // score matchload pinnacle
  claw.set_value(!claw_state);
  claw_state = !claw_state;

  // phase 4, second time: repeat matchload sequence
  // 4.1: grab matchload

  // turn towards, then drive to -47, -57 backwards with speed limit 70
  // (back out of alliance goal)
  chassis.turnToPoint(-48, -57, 1000, {.forwards = false, .maxSpeed = max_speed});
  chassis.moveToPoint(-48, -57, 1000, {.forwards = false, .maxSpeed = max_speed});

  // Move down: lower the lift back to its starting position (action will be
  // done while moving)
  pros::delay(250);
  lift_pos = lift_enc.get_position();
  while (lift_pos > autons::inchesToCdeg(2)) {
    lift.move(lift_pos > autons::inchesToCdeg(2.5) ? -100 : -25);
    pros::delay(40);
    lift_pos = lift_enc.get_position();
  }
  lift.move(0);

  // turn towards, then drive to -62.5, -57 forwards with speed limit 70
  // (drive into matchloader)
  chassis.turnToPoint(-61.5, -57, 1000, {.maxSpeed = max_speed});
  chassis.moveToPoint(-61.5, -57, 1000, {.maxSpeed = max_speed});

  // wait for the chassis to finish moving before picking up the matchload
  chassis.waitUntilDone();
  pros::delay(100);

  // grab the matchload
  claw.set_value(!claw_state);
  claw_state = !claw_state;

  // 4.2: score matchload

  // turn towards, then drive to -47, -57 backwards with speed limit 70
  // (back out of matchloader)
  chassis.turnToPoint(-48, -57, 1000, {.forwards = false, .maxSpeed = max_speed});
  chassis.moveToPoint(-48, -57, 1000, {.forwards = false, .maxSpeed = max_speed});

  // turn towards, then drive to -47, -30.5 forwards with speed limit 70
  // (drive to alliance goal)
  chassis.turnToPoint(-48, -30.5, 1000, {.maxSpeed = max_speed});
  chassis.moveToPoint(-48, -30.5, 1000, {.maxSpeed = max_speed});

  // Move up: generic lift function - two pinnacles up
  while (lift_pos < autons::inchesToCdeg(26)) {
    lift.move(lift_pos < autons::inchesToCdeg(25) ? 100 : 25);
    pros::delay(40);
    lift_pos = lift_enc.get_position();
  }
  lift.move(0);
 
  // wait for the chassis to finish moving before scoring
  chassis.waitUntilDone();
 
  // score matchload pinnacle
  claw.set_value(!claw_state);
  claw_state = !claw_state;

  chassis.turnToPoint(-48, -32, 500, {.forwards= false, .maxSpeed = max_speed});
  chassis.moveToPoint(-48, -32, 1000, {.forwards = false, .maxSpeed = max_speed});

    lift_pos = lift_enc.get_position();
    while (lift_pos > autons::inchesToCdeg(5.75)) {
      lift.move(lift_pos > autons::inchesToCdeg(6.5) ? -100 : -25);
      pros::delay(40);
      lift_pos = lift_enc.get_position();
    }
  lift.move(0);

  chassis.turnToPoint(-48, -30.5, 500, {.maxSpeed = max_speed});
  chassis.moveToPoint(-48, -30.5, 1000, {.maxSpeed = max_speed});

  claw.set_value(!claw_state);
  claw_state = !claw_state;

  while (lift_pos < autons::inchesToCdeg(15)) {
    lift.move(lift_pos < autons::inchesToCdeg(14) ? 100 : 25);
    pros::delay(40);
    lift_pos = lift_enc.get_position();
  }
  lift.move(0);

  chassis.turnToPoint(-48, -30, 500, {.forwards= false, .maxSpeed = max_speed});
  chassis.moveToPoint(-48, -30, 1000, {.forwards = false, .maxSpeed = max_speed});

  chassis.turnToPoint(-6, -6, 100, {.maxSpeed = 50});
  chassis.moveToPoint(-6, -6, 1000, {.maxSpeed = 50});

  claw.set_value(!claw_state);
  claw_state = !claw_state;
}
