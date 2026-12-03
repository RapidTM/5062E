#pragma once

#include <cstddef>

namespace auton_selector {
// Create Structure for auton Routines
struct Routine {
    const char* name;
    const char* description;
    void (*file_loc)();
};

// Create object structure that holdes Routines to display on the ui
struct RoutineTable {
    const Routine* data;
    std::size_t count;
};

// Defined alongside the autonomous routines in auton.cpp.
RoutineTable routines(); // table storing all valid routines
std::size_t selected(); // index
bool selectionLocked();
bool confirm(std::size_t index);
void runSelected();
} // namespace auton_selector
