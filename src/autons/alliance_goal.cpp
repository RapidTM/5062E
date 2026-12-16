#include "autons.hpp"
#include "comp.hpp"

void autons::allianceGoal() {
  using namespace robot;

  /**
   * Alliance goal score (23pt)
   * Start at -61.6, -50, 270 degrees
   * Preload with alliance color oreinted up
   */

  // set assembly motors to lock position when not moving
  lift.set_brake_mode(pros::E_MOTOR_BRAKE_HOLD);

  // claw starts closed
  const int max_speed = 127;

  // reset the pose of the robot to the known starting position
  chassis.setPose(-62.6, -49.7, 270);

  // phase 1: score preload in alliance goal

  // turn towards, then drive to -40, -50 backwards with speed limit 70
  // (push ground pins out of the way)
  autons::turnToMoveTo(-48, -49.7, 1000, 1500, max_speed, false);

  // turn towards, then drive to -47, -30.5 forwards with speed limit 70
  // (drive to alliance goal)
  autons::turnToMoveTo(-48, -29, 1000, 2000, max_speed);

  // Move up: generic lift function - just above alliance goal
  autons::liftMoveTo(5.5);

  // wait for the chassis to finish moving before scoring
  chassis.waitUntilDone();

  // score preload pin
  claw.set_value(!claw_state);
  claw_state = !claw_state;

  // phase 2: matchload

  // turn towards, then drive to -47, -57 backwards with speed limit 70
  // (drive right in front of matchloader)
  autons::turnToMoveTo(-48, -58.5, 1000, 1500, max_speed, false);
  pros::delay(250);

  // Move down: lower the lift to the base position
  autons::liftMoveTo(2);

  // turn towards, then drive to -62.5, -57 forwards with speed limit 70
  // (drive into matchloader)
  autons::turnToMoveTo(-63.5, -58.5, 1000, 1500, max_speed);

  // wait for the chassis to finish moving before picking up the matchload
  chassis.waitUntilDone();
  pros::delay(100);

  // grab the matchload
  claw.set_value(!claw_state);
  claw_state = !claw_state;

  // phase 3: score matchload in alliance goal

  // turn towards, then drive to -47, -57 backwards with speed limit 70
  // (back out of matchloader)
  autons::turnToMoveTo(-48, -58.5, 1000, 1500, max_speed, false);

  // turn towards, then drive to -47, -30.5 forwards with speed limit 70
  // (drive to alliance goal)
  autons::turnToMoveTo(-48, -30, 1000, 1500, max_speed);

  // Move up: generic lift function - one pinnacle up
  autons::liftMoveTo(10);

  // wait for the chassis to finish moving before scoring
  chassis.waitUntilDone();

  // score matchload pinnacle
  claw.set_value(!claw_state);
  claw_state = !claw_state;

  // phase 4: repeat matchload sequence
  // 4.1: grab matchload

  // turn towards, then drive to -47, -57 backwards with speed limit 70
  // (back out of alliance goal)
  autons::turnToMoveTo(-48, -58.5, 1000, 1500, max_speed, false);

  // Move down: lower the lift back to its starting position (action will be
  // done while moving)
  autons::liftMoveTo(2);

  // turn towards, then drive to -62.5, -57 forwards with speed limit 70
  // (drive into matchloader)
  autons::turnToMoveTo(-63.5, -58.5, 1000, 1500, max_speed);

  // wait for the chassis to finish moving before picking up the matchload
  chassis.waitUntilDone();
  pros::delay(100);

  // grab the matchload
  claw.set_value(!claw_state);
  claw_state = !claw_state;

  // 4.2: score matchload

  // turn towards, then drive to -47, -57 backwards with speed limit 70
  // (back out of matchloader)
  autons::turnToMoveTo(-48, -58.5, 1000, 1500, max_speed, false);

  // turn towards, then drive to -47, -30.5 forwards with speed limit 70
  // (drive to alliance goal)
  autons::turnToMoveTo(-48, -30, 1000, 1500, max_speed);

  // Move up: generic lift function - two pinnacles up
  autons::liftMoveTo(18);

  // wait for the chassis to finish moving before scoring
  chassis.waitUntilDone();

  // score matchload pinnacle
  claw.set_value(!claw_state);
  claw_state = !claw_state;
}
