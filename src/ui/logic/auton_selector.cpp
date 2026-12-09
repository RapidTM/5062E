#include "ui/logic/auton_selector.hpp"
#include "pros/misc.hpp"
#include <atomic>

namespace auton_selector {
namespace {
// Create object to store index of confirmed routine
std::atomic<std::size_t> confirmed_routine{0};
} // namespace

// Returns index of confirmed routine
std::size_t selected() { return confirmed_routine.load(); }

// Allow routine selection changes only when robot is disabled and not in
// an active field or comp auton.
bool selectionLocked() {
  // Allow configuration on the bench without field control. Never change
  // the confirmed selection during enabled autonomous or a field match.
  return !pros::competition::is_disabled() &&
         (pros::competition::is_connected() ||
          pros::competition::is_autonomous());
}

// Validates that index is the correct confirmed routine and that the robot is
// enabled.
bool confirm(std::size_t index) {
  // Copy routinetable in auton.cpp
  const auto table = routines();

  // Validate index
  if (index >= table.count || selectionLocked())
    return false;
  confirmed_routine.store(index);
  return true;
}

//
void runSelected() {
  const auto table = routines();
  const auto index = selected(); // Snapshot once at autonomous entry.

  // Checks that index is within table and that the selected auton has a file
  // location.
  if (index < table.count && table.data[index].file_loc) {
    table.data[index].file_loc(); // Run auton
  }
}
} // namespace auton_selector
