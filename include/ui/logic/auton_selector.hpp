#pragma once

#include <cstddef>

namespace auton_selector {
// Create Structure for auton Routines
struct Routine {
    const char* name;
    const char* description;
    void (*run)();
};

struct RoutineTable {
    const Routine* data;
    std::size_t count;
};

// Defined alongside the autonomous routines in auton.cpp.
RoutineTable routines();
std::size_t selected();
bool selectionLocked();
bool confirm(std::size_t index);
void runSelected();
} // namespace auton_selector
