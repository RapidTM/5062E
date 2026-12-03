#include "ui/logic/auton_selector.hpp"
#include "pros/misc.hpp"
#include <atomic>

namespace auton_selector {
namespace {
std::atomic<std::size_t> confirmed{0};
}

std::size_t selected() {
    return confirmed.load();
}

bool selectionLocked() {
    // Allow configuration on the bench without field control. Never change
    // the confirmed selection during enabled autonomous or a field match.
    return !pros::competition::is_disabled() &&
           (pros::competition::is_connected() ||
            pros::competition::is_autonomous());
}

bool confirm(std::size_t index) {
    const auto table = routines();
    if (index >= table.count || selectionLocked()) return false;
    confirmed.store(index);
    return true;
}

void runSelected() {
    const auto table = routines();
    const auto index = selected(); // Snapshot once at autonomous entry.
    if (index < table.count && table.data[index].run) {
        table.data[index].run();
    }
}
} // namespace auton_selector
