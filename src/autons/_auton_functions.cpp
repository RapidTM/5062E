#include "autons.hpp"
#include "comp.hpp"
#include "ui/logic/auton_selector.hpp"

namespace autons {

const double conv_factor = 3.75 / 36000 * 3;

double cdegToInches(const int cdeg) { return cdeg * conv_factor + 2; }
double inchesToCdeg(const double inches) { return (inches - 2) / conv_factor; }

void liftMoveTo(const double height_inches, const int speed,
                const double cushion_distance, const int cushion_speed) {

  const double height_cdeg = autons::inchesToCdeg(height_inches);
  const double cushion_distance_cdeg = autons::inchesToCdeg(cushion_distance);

  int lift_pos = robot::lift_enc.get_position();

  if (height_cdeg > lift_pos) {

    // Move up
    while (height_cdeg > lift_pos) {
      robot::lift.move(autons::inchesToCdeg(height_inches - cushion_distance) >
                               lift_pos
                           ? speed
                           : cushion_speed);
      pros::delay(40);
      lift_pos = robot::lift_enc.get_position();
    }
  } else {

    // Move down
    while (height_cdeg < lift_pos) {
      robot::lift.move(autons::inchesToCdeg(height_inches + cushion_distance) <
                               lift_pos
                           ? -speed
                           : -cushion_speed);
      pros::delay(40);
      lift_pos = robot::lift_enc.get_position();
    }
  }
  robot::lift.move(0);
}

void turnToMoveTo(const float x, const float y, const int turn_timeout,
                  const int move_timeout, const int max_speed,
                  const bool forward) {

  const float max_speed_move = max_speed;
  robot::chassis.turnToPoint(x, y, turn_timeout,
                             {.forwards = forward, .maxSpeed = max_speed});
  robot::chassis.moveToPoint(x, y, move_timeout,
                             {.forwards = forward, .maxSpeed = max_speed_move});
}
} // namespace autons