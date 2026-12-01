#include "pid_tuner.hpp"
#include "comp.hpp"
#include <array>
#include <atomic>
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

    // Motion Collection
    double startX = 0;
    double startY = 0;
    double startTheta = 0;

    double previousTheta = 0;
    double angularDisplacement = 0;

    constexpr double pi = 3.141592653589793;

    double getDisplacement() {
      const auto pose = robot::chassis.getPose();

      switch (selectedController()) {
      case Controller::Lateral: {
        double dx = pose.x - startX;
        double dy = pose.y - startY;

        double theta = startTheta * pi / 180.0;

        return dx * std::sin(theta) + dy * std::cos(theta);
      }

      case Controller::Angular: {
        double delta = std::remainder(pose.theta - previousTheta, 360.0);

        angularDisplacement += delta;
        previousTheta = pose.theta;

        return angularDisplacement;
      }

      case Controller::Lift:
        return 0.0;
      }

      return 0.0;
    }

    // Motion Initiation
    enum class MotionState {
      Idle,
      Queued,
      Active,
      Finished,
      Cancelled,
      Rejected
    };

    struct MotionRequest {
      Controller controller;
      double target;
      int timeoutMs;

      double x;
      double y;
      double theta;

      uint32_t queuedAt;
    };

    MotionRequest motionRequest{};

    std::atomic<MotionState> motionState{MotionState::Idle};

    std::atomic<bool> stopRequested{false};

    bool practiceAllowed() {
      return !pros::competition::is_disabled() &&
             !pros::competition::is_autonomous() &&
             !pros::competition::is_connected() &&
             robot::controller.is_connected() == 1 &&
             robot::controller.get_digital(pros::E_CONTROLLER_DIGITAL_Y) == 1;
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
  if (motionBusy() || currentResponse.running)
    return;

  if (!practiceAllowed()) {
    status = "Practice only - hold Y";
    return;
  }

  if (currentResponse.running)
    return;

  if (!working[current].defaultsKnown) {
    status = "Controller not configured";
    return;
  }

  if (working[current].timeoutMs <= 0) {
    status = "Invalid timeout";
    return;
  }

  const auto pose = robot::chassis.getPose();

  if (!std::isfinite(pose.x) || !std::isfinite(pose.y) ||
      !std::isfinite(pose.theta)) {
    status = "Invalid odometry";
    return;
  }

  // Record the initial pose.
  startX = pose.x;
  startY = pose.y;
  startTheta = pose.theta;

  previousTheta = pose.theta;
  angularDisplacement = 0.0;

  // Initialize the response.
  currentResponse = Response{};

  currentResponse.target = working[current].target;
  currentResponse.timeoutMs = working[current].timeoutMs;
  currentResponse.running = true;

  // Initial relative position is zero.
  currentResponse.samples[0] = {0, currentResponse.target, 0.0};

  currentResponse.count = 1;

  motionRequest = {selectedController(),
                   currentResponse.target,
                   currentResponse.timeoutMs,
                   startX,
                   startY,
                   startTheta,
                   pros::millis()};

  stopRequested.store(false);
  motionState.store(MotionState::Queued);

  status = "Motion requested";
}

void requestStop() {
  stopRequested.store(true);

  currentResponse.running = false;

  status = "Stop requested";
}

const char* statusText() { return status; }

void collectSample(uint32_t elapsedMs) {
  auto &r = currentResponse;

  if (!r.running)
    return;

  if (elapsedMs > static_cast<uint32_t>(r.timeoutMs)) {
    r.running = false;
    status = "Recording complete";
    return;
  }

  if (r.count >= responsePointCount) {
    r.running = false;
    status = "Buffer full";
    return;
  }

  double actual = getDisplacement();

  if (!std::isfinite(actual)) {
    r.running = false;
    status = "Invalid measurement";
    return;
  }

  // Determine the corresponding chart index.
  auto indexFor = [&](uint32_t time) {
    return std::lround(static_cast<double>(time) * (responsePointCount - 1) /
                       r.timeoutMs);
  };

  // Avoid recording two samples for the same slot.
  if (r.count > 0 &&
      indexFor(elapsedMs) <= indexFor(r.samples[r.count - 1].timeMs)) {
    return;
  }

  r.samples[r.count++] = {elapsedMs, r.target, actual};

  if (elapsedMs == static_cast<uint32_t>(r.timeoutMs)) {
    r.running = false;
    status = "Recording complete";
  }
}

// Motion Initiation
bool motionBusy() {
  auto state = motionState.load();

  return state == MotionState::Queued || state == MotionState::Active;
}

} // namespace pid_tuner
