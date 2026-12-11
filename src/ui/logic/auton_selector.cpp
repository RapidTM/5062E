#include "ui/logic/auton_selector.hpp"
#include "comp.hpp"
#include "pros/misc.hpp"
#include <atomic>
#include <cstdio>
#include <string>

// Checks if the robot is safe to move automatically.
// Allow motion only when robot is disabled and not in an active field or auton
// mode.
bool robot::notClearedToMove() {
  return !pros::competition::is_disabled() &&
         (pros::competition::is_connected() ||
          pros::competition::is_autonomous());
}
namespace auton_selector {
namespace {
// Create object to store index of confirmed routine
std::atomic<std::size_t> confirmed_routine_index{0};
} // namespace

void writeAutonIndex(std::size_t value) {
  FILE *file = fopen("/usd/auton.txt", "w");
  if (file != nullptr) {
    fprintf(file, "%zu", value);
    fclose(file);
  }
}

int readAutonIndex() {
  std::size_t var = 0;
  FILE *file = fopen("/usd/auton.txt", "r");
  if (file != nullptr) {
    fscanf(file, "%zu", &var);
    fclose(file);
  }
  return var;
}

void initAutonIndex() { confirmed_routine_index.store(readAutonIndex()); }

// Returns index of confirmed routine
std::size_t selected() { return confirmed_routine_index.load(); }
// Validates that index is in the table and that the robot can safely move
bool confirm(std::size_t index) {
  // Copy routine table in auton.cpp
  const auto table = routines();

  // Validate index
  if (index >= table.count || robot::notClearedToMove())
    return false;

  // Save index
  confirmed_routine_index.store(index);
  writeAutonIndex(selected());
  return true;
}

void runSelected() {
  const auto table = routines();
  const auto index = selected();

  const bool file_loc_exists = table.data[index].file_loc;

  // Checks that index is within table and that the selected auton has a file
  // location.
  if (index < table.count && file_loc_exists) {
    table.data[index].file_loc(); // Run auton
  }
}
} // namespace auton_selector
