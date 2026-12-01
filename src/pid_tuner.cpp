#include "comp.hpp"
#include "pid_tuner.hpp"
#include <array>
#include <cmath>

namespace pid_tuner {
    namespace {
    // Set up PID arrays
    std::array<Profile, 3> initial{};
    std::array<Profile, 3> working{};
    std::array<Profile, 3> stored{};

    Response currentResponse{};

    // Helper function to convert LemLib PID Controllers into 'Settings' object with metadata for PID tuner.
    Settings fromLemLib(const lemlib::ControllerSettings &s) {
      return {s.kP,         s.kI,
              s.kD,         s.windupRange,
              s.smallError, static_cast<int>(s.smallErrorTimeout),
              s.largeError, static_cast<int>(s.largeErrorTimeout),
              s.slew};
    }

    // Set up Step Button 
    std::size_t current = 0;
    constexpr double steps[] = {0.001, 0.01, 0.1, 1.0};
    std::size_t step = 2;
    const char* status = "UI only - no motion";

    void selectionStatus() {
        status = working[current].defaultsKnown
            ? "UI only - no motion" : "Lift defaults not configured";
    }
    } // namespace

    // Make Linear, Angular, and Lift LemLib PID Controllers into Settings objects
    void init() {
      initial = {{{fromLemLib(robot::linearController), 24, 2000, true},
                  {fromLemLib(robot::angularController), 90, 2000, true},
                  {{}, 0, 2000, false}}};

      working = initial;
      stored = initial;
    }

Controller selectedController() { return static_cast<Controller>(current); }
bool selectController(std::size_t index) {
    if (index >= working.size()) return false;
    current = index;
    currentResponse = Response{};
    selectionStatus();
    return true;
}

const Profile& edited() { return working[current]; }
const Profile& saved() { return stored[current]; }
const Profile& defaults() { return initial[current]; }

const Response &response() { return currentResponse; }

double increment() { return steps[step]; }
void cycleIncrement() { step = (step + 1) % (sizeof(steps)/sizeof(steps[0])); }

void adjust(Gain gain, int direction) {
    if (direction != 1 && direction != -1) return;

    auto& s = working[current].gains;
    double* value = nullptr;
    switch (gain) {
        case Gain::kP: value = &s.kP; break;
        case Gain::kI: value = &s.kI; break;
        case Gain::kD: value = &s.kD; break;
    }
    if (!value) return;
    double next = std::round((*value + increment()*direction)*1000.0)/1000.0;
    // Display bounds only, not validated physical-controller limits.
    if (next < 0.0) next = 0.0;
    if (next > 999.999) next = 999.999;
    *value = next;
    status = "Edited - not applied";
}
void reset() {
    working[current] = stored[current];
    status = "Restored RAM-saved values";
}

void save() {
    stored[current] = working[current];
    status = "Saved in RAM only";
}

void requestTest() {
  if (currentResponse.running)
    return;

  if (!working[current].defaultsKnown) {
    status = "Controller not configured";
    return;
  }

  currentResponse = Response{};

  currentResponse.target = working[current].target;
  currentResponse.timeoutMs = working[current].timeoutMs;

  if (currentResponse.timeoutMs <= 0) {
    status = "Invalid timeout";
    return;
  }

  currentResponse.running = true;

  status = "Simulated response";
}

void requestStop() {
  if (!currentResponse.running) {
    status = "No active test";
    return;
  }

  currentResponse.running = false;
  status = "Preview stopped";
}

const char* statusText() { return status; }


// Simulated PID Generator to bypass needing hardware - courtesy of ChatGPT
void advancePreview(uint32_t elapsedMs) {
  auto &r = currentResponse;

  if (!r.running)
    return;

  while (r.count < responsePointCount) {

    double fraction = static_cast<double>(r.count) / (responsePointCount - 1);

    uint32_t sampleTime = static_cast<uint32_t>(fraction * r.timeoutMs);

    if (sampleTime > elapsedMs)
      break;

    double t = sampleTime / 1000.0;

    double actual =
        r.target *
        (1.0 - std::exp(-4.0 * t) *
                   (std::cos(6.0 * t) + (4.0 / 6.0) * std::sin(6.0 * t)));

    r.samples[r.count++] = {sampleTime, r.target, actual};
  }

  if (r.count == responsePointCount) {
    r.running = false;
    status = "Preview complete";
  }
}


} // namespace pid_tuner
