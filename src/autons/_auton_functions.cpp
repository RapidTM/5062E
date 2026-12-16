#include "autons.hpp"
#include "comp.hpp"
#include "ui/logic/auton_selector.hpp"

namespace autons {

const double conv_factor = 3.75 / 36000 * 3;

double cdegToInches(const int cdeg) { return cdeg * conv_factor + 2; }
double inchesToCdeg(const double inches) { return (inches - 2) / conv_factor; }

void liftMoveTo(const double height_inches, const int speed = 100,
                const double cushion_distance = 1,
                const int cushion_speed = 25) {

  const double height_cdeg = autons::inchesToCdeg(height_inches);
  const double cushion_distance_cdeg = autons::inchesToCdeg(cushion_distance);

  int lift_pos = robot::lift_enc.get_position();

  if (height_cdeg > lift_pos) {
    while (height_cdeg < lift_pos) {
      robot::lift.move(cushion_distance_cdeg < lift_pos ? speed
                                                        : cushion_speed);
      pros::delay(40);
      lift_pos = robot::lift_enc.get_position();
    }
  } else {
    while (height_cdeg > lift_pos) {
      robot::lift.move(cushion_distance_cdeg > lift_pos ? speed
                                                        : cushion_speed);
      pros::delay(40);
      lift_pos = robot::lift_enc.get_position();
    }
  }
  robot::lift.move(0);
}
} // namespace autons