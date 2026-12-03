#include "autons.hpp"
#include "comp.hpp"
#include "ui/logic/auton_selector.hpp"

namespace auton_selector {
// Table of valid autons. The ui dropdown is generated from this table; no EEZ
// changes are needed to add entries.
RoutineTable routines() {
  static constexpr Routine available[] = {
      {"No auton", "Do nothing during autonomous.", nullptr},
      {"Alliance goal (5 pt)", "Score the preload in the alliance goal.",
       &autons::allianceGoal},
      // {"Red Left", "Red alliance, left side.", &autons::redLeft},
      // {"Red Right", "Red alliance, right side.", &autons::redRight},
      // {"Blue Left", "Blue alliance, left side.", &autons::blueLeft},
      // {"Blue Right", "Blue alliance, right side.", &autons::blueRight},
      // {"Skills", "Programming skills.", &autons::skills},
  };
  return {available, std::size(available)};
}
} // namespace auton_selector

// Run auton at correct location
void robot::auton() { auton_selector::runSelected(); }