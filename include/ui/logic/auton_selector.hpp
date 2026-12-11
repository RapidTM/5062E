#pragma once

#include <atomic>
#include <cstddef>


namespace auton_selector {
// Structure for auton Routines
struct Routine {
  const char *name;
  const char *description;
  void (*file_loc)();
};

// Structure that holdes Routines to display on the ui
struct RoutineTable {
  const Routine *data;
  std::size_t count;
};

// Defined alongside the autonomous routines in auton.cpp.
RoutineTable routines(); // table storing all declared routines
std::size_t selected();  // index
bool confirm(std::size_t index);
void runSelected();
void initAutonIndex();
} // namespace auton_selector
