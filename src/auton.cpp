#include "autons.hpp"
#include "comp.hpp"
#include "ui/logic/auton_selector.hpp"

// Register only complete, tested routines here. The dropdown is generated
// from this table; no EEZ changes are needed to add entries.
auton_selector::RoutineTable auton_selector::routines() {
  static constexpr Routine available[] = {
    {"Alliance goal (5 pt)", "Score the preload in the alliance goal.",
       &autons::allianceGoal},
    {"Skills (23 pt)", "Score the preload in the alliance goal, then grab and score the matchload.",
       &autons::skills},
    {"No auton", "Do nothing during autonomous.", nullptr},
    {"Motion chaining test", "NOT for match use", &autons::motionTest},
  };
  return {available, sizeof(available) / sizeof(available[0])};
}

void robot::auton() { auton_selector::runSelected(); }
