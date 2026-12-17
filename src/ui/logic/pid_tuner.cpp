#include "ui/logic/pid_tuner.hpp"
#include "comp.hpp"
#include "lemlib/pid.hpp"
#include <algorithm>
#include <atomic>
#include <cmath>
#include <optional>

namespace pid_tuner {
namespace {
std::array<Profile, 3> initial{}, working{}, stored{};
std::size_t current = 0, step = 2;
constexpr double steps[] = {0.001, 0.01, 0.1, 1.0, 10.0};
constexpr double pi = 3.141592653589793;

// This is a separate, reduced-output practice controller. It never changes
// the autonomous chassis's internal PIDs. Review on a simulator first.
constexpr double output_limit = 127.0; // command units, not a speed guarantee
constexpr double output_step = 3.0;    // maximum change per 10 ms update
constexpr uint32_t update_period_ms = 10;
constexpr uint32_t queue_lifetime_ms = 250;
constexpr uint32_t maximum_update_gap_ms = 60;

enum class State { Idle, Queued, Active, Finished, Cancelled, Rejected };
std::atomic<State> state{State::Idle};
std::atomic<bool> stop_requested{false}, driver_ready{false};
std::atomic<uint32_t> driver_epoch{0};
std::atomic<const char *> status{"Ready - hold Y to run"};

struct Request {
  Controller controller{};
  Profile profile{};
  uint32_t queued_at = 0, epoch = 0;
};

// UI writes request only while idle/terminal; driver reads after Queued is
// published. The driver owns run state and publishes immutable samples.
Request request{};
std::array<Sample, response_point_count> samples{};
std::atomic<std::size_t> published_count{0};

// Response metadata is UI-owned; driver never modifies it.
double response_target = 0;
int response_timeout = 0;

struct Run {
  Request config{};
  std::optional<lemlib::PID> pid;
  double x = 0, y = 0, theta = 0, previous_theta = 0, angle = 0;
  double last_output = 0;
  uint32_t started = 0, last_update = 0;
  std::optional<uint32_t> small_since, large_since;
};

Run run{}; // driver task only; no live PID is ever replaced

bool busy(State s) { return s == State::Queued || s == State::Active; }

Settings fromLemLib(const lemlib::ControllerSettings &s) {
  return {s.kP,         s.kI,
          s.kD,         s.windupRange,
          s.smallError, static_cast<int>(s.smallErrorTimeout),
          s.largeError, static_cast<int>(s.largeErrorTimeout),
          s.slew};
}

void selectionStatus() {
  status.store(working[current].defaults_known ? "Ready - hold Y to run"
                                               : "Lift not configured");
}

bool practiceAllowed() {
  return driver_ready.load() && !pros::competition::is_disabled() &&
         !pros::competition::is_autonomous() &&
         !pros::competition::is_connected(); //&&
  // robot::controller.is_connected() == 1 &&
  // robot::controller.get_digital(pros::E_CONTROLLER_DIGITAL_Y) == 1 &&
  // std::abs(robot::controller.get_analog(pros::E_CONTROLLER_ANALOG_LEFT_Y)) <=
  // 5 &&
  // std::abs(robot::controller.get_analog(pros::E_CONTROLLER_ANALOG_RIGHT_X))
  // <= 5;
}

void stopDrive() {
  robot::left_motors.brake();
  robot::right_motors.brake();
}

void stopMechanisms() { robot::lift.move_velocity(0); }

void finish(State result, const char *text) {
  stopDrive();
  stopMechanisms();
  run.pid.reset();
  status.store(text);
  state.store(
      result); // publish only after motor commands and sample writes finish
}

bool validPose(const lemlib::Pose &p) {
  return std::isfinite(p.x) && std::isfinite(p.y) && std::isfinite(p.theta);
}

bool validProfile(const Profile &p, Controller c) {
  const auto &g = p.gains;
  return p.defaults_known && c != Controller::Lift && std::isfinite(p.target) &&
         p.target != 0 &&
         std::abs(p.target) <= (c == Controller::Angular ? 90.0 : 24.0) &&
         p.timeout_ms >= 100 && p.timeout_ms <= 2000 && std::isfinite(g.kP) &&
         std::isfinite(g.kI) && std::isfinite(g.kD) && g.kP >= 0 && g.kI >= 0 &&
         g.kD >= 0 && g.kP <= 999.999 && g.kI <= 999.999 && g.kD <= 999.999 &&
         std::isfinite(g.windup_range) && g.windup_range >= 0 &&
         std::isfinite(g.slew) && g.slew >= 0 && std::isfinite(g.small_error) &&
         g.small_error >= 0 && g.small_error_timeout >= 0 &&
         std::isfinite(g.large_error) && g.large_error >= 0 &&
         g.large_error_timeout >= 0;
}

std::size_t chartIndex(uint32_t elapsed, int timeout) {
  return static_cast<std::size_t>(uint64_t(elapsed) *
                                  (response_point_count - 1) / timeout);
}

void publishSample(uint32_t elapsed, double actual) {
  const auto n = published_count.load(std::memory_order_relaxed);
  const auto timeout = run.config.profile.timeout_ms;

  if (elapsed > static_cast<uint32_t>(timeout) || n >= samples.size())
    return;

  if (n && chartIndex(elapsed, timeout) <=
               chartIndex(samples[n - 1].time_ms, timeout))
    return;

  samples[n] = {elapsed, run.config.profile.target, actual};
  published_count.store(n + 1, std::memory_order_release);
}

bool settled(std::optional<uint32_t> &since, double error, double tolerance,
             int duration, uint32_t now) {
  if (tolerance <= 0 || duration <= 0 || std::abs(error) > tolerance) {
    since.reset();
    return false;
  }

  if (!since)
    since = now;

  return now - *since >= static_cast<uint32_t>(duration);
}

} // namespace

void init() {
  initial = {{{fromLemLib(robot::linear_pid), 24, 2000, true},
              {fromLemLib(robot::angular_pid), 90, 2000, true},
              {{}, 0, 2000, false}}};

  working = stored = initial;
  selectionStatus();
}

Controller selectedController() { return static_cast<Controller>(current); }

bool motionBusy() { return busy(state.load()); }

bool selectController(std::size_t index) {
  if (motionBusy() || index >= working.size())
    return false;

  current = index;
  published_count.store(0);
  response_target = 0;
  response_timeout = 0;
  selectionStatus();

  return true;
}

const Profile &edited() { return working[current]; }

const Profile &saved() { return stored[current]; }

const Profile &defaults() { return initial[current]; }

double increment() { return steps[step]; }

void cycleIncrement() {
  if (!motionBusy())
    step = (step + 1) % (sizeof(steps) / sizeof(steps[0]));
}

void adjust(Gain gain, int direction) {
  if (motionBusy() || (direction != 1 && direction != -1))
    return;

  auto &g = working[current].gains;
  double *value = nullptr;

  switch (gain) {
  case Gain::kP:
    value = &g.kP;
    break;
  case Gain::kI:
    value = &g.kI;
    break;
  case Gain::kD:
    value = &g.kD;
    break;
  }

  if (value)
    *value =
        std::clamp(std::round((*value + increment() * direction) * 1000) / 1000,
                   0.0, 999.999);

  status.store("Edited - used on next test");
}

void reset() {
  if (motionBusy())
    return;

  working[current] = stored[current];
  status.store("Restored RAM-saved values");
}

void save() {
  if (motionBusy())
    return;

  stored[current] = working[current];
  status.store("Saved in RAM only");
}

bool requestTest() {
  if (motionBusy())
    return false;

  const auto epoch = driver_epoch.load();

  if (!practiceAllowed()) {
    status.store("Practice only - hold Y, sticks neutral");
    return false;
  }

  if (!validProfile(edited(), selectedController())) {
    status.store("Invalid or unsupported test");
    return false;
  }

  request = {selectedController(), edited(), pros::millis(), epoch};
  response_target = request.profile.target;
  response_timeout = request.profile.timeout_ms;
  published_count.store(0);
  stop_requested.store(false);
  status.store("Test queued");
  state.store(State::Queued, std::memory_order_release);

  // Do not allow a request to survive a mode transition.
  if (driver_epoch.load() != epoch || !driver_ready.load()) {
    stop_requested.store(true);
    State queued = State::Queued;

    if (state.compare_exchange_strong(queued, State::Rejected))
      status.store("Mode changed");
  }

  return true;
}

void requestStop() {
  if (motionBusy())
    stop_requested.store(true);
}

const char *statusText() { return status.load(); }

Response response() {
  Response out{};
  out.target = response_target;
  out.timeout_ms = response_timeout;
  out.running = motionBusy();
  out.count = published_count.load(std::memory_order_acquire);

  for (std::size_t i = 0; i < out.count; ++i)
    out.samples[i] = samples[i];

  return out;
}

void beginDriverControl() { driver_ready.store(true); }

// Call from competition lifecycle callbacks after the prior driver task stops.
void abortMotionTest() {
  driver_ready.store(false);
  driver_epoch.fetch_add(1);
  stop_requested.store(true);

  const auto previous = state.load();

  if (busy(previous)) {
    if (previous == State::Active) {
      stopDrive();
      stopMechanisms();
    }

    status.store("Cancelled - mode changed");
    state.store(State::Cancelled);
  }
}

bool serviceMotion() {
  const auto s = state.load(std::memory_order_acquire);

  if (!busy(s))
    return false;

  const uint32_t now = pros::millis();

  if (s == State::Queued) {
    if (stop_requested.load() || !practiceAllowed() ||
        now - request.queued_at > queue_lifetime_ms ||
        request.epoch != driver_epoch.load() ||
        !validProfile(request.profile, request.controller) ||
        robot::chassis.isInMotion()) {
      status.store("Request cancelled or chassis busy");
      state.store(State::Rejected);
      return true;
    }

    // Configure every drive motor before the first stop. Leave BRAKE selected.
    constexpr auto mode = pros::MotorBrake::brake;

    const auto left = robot::left_motors.set_brake_mode_all(mode);
    const auto right = robot::right_motors.set_brake_mode_all(mode);

    if (left != 1 || right != 1) {
      finish(State::Rejected, "Drive brake setup failed");
      return true;
    }

    stopDrive();
    stopMechanisms();

    const auto p = robot::chassis.getPose();

    if (!validPose(p)) {
      finish(State::Rejected, "Invalid odometry");
      return true;
    }

    run.config = request;

    const auto &g = run.config.profile.gains;

    run.pid.emplace(g.kP, g.kI, g.kD, g.windup_range, true);

    run.x = p.x;
    run.y = p.y;
    run.theta = run.previous_theta = p.theta;
    run.angle = run.last_output = 0;

    run.small_since.reset();
    run.large_since.reset();

    run.started = run.last_update = pros::millis();

    publishSample(0, 0);
    status.store("Running - limited step test");
    state.store(State::Active);

    return true;
  }

  if (stop_requested.load() || !practiceAllowed()) {
    finish(State::Cancelled, "Stopped - authorization lost");
    return true;
  }

  const auto elapsed = now - run.started;
  const auto gap = now - run.last_update;

  if (gap > maximum_update_gap_ms) {
    finish(State::Cancelled, "Stopped - control delay");
    return true;
  }

  if (elapsed > static_cast<uint32_t>(run.config.profile.timeout_ms)) {
    finish(State::Finished, "Time limit reached");
    return true;
  }

  if (gap < update_period_ms)
    return true;

  run.last_update = now;

  const auto p = robot::chassis.getPose();

  if (!validPose(p)) {
    finish(State::Cancelled, "Invalid odometry");
    return true;
  }

  const auto &profile = run.config.profile;
  const auto &g = profile.gains;

  const double dx = p.x - run.x, dy = p.y - run.y;
  const double heading = run.theta * pi / 180;

  const double forward = dx * std::sin(heading) + dy * std::cos(heading);
  const double sideways = dx * std::cos(heading) - dy * std::sin(heading);

  run.angle += std::remainder(p.theta - run.previous_theta, 360.0);
  run.previous_theta = p.theta;

  const bool lateral = run.config.controller == Controller::Lateral;
  const double actual = lateral ? forward : run.angle;

  // Bound excursions; stop a straight test if it turns or drifts significantly.
  if (!std::isfinite(actual) ||
      std::abs(actual) > std::abs(profile.target) * 1.5 + 1 ||
      (lateral && (std::abs(run.angle) > 15 || std::abs(sideways) > 4)) ||
      (!lateral && std::hypot(dx, dy) > 4)) {
    finish(State::Cancelled, "Stopped - unexpected motion");
    return true;
  }

  publishSample(elapsed, actual);

  if (elapsed >= static_cast<uint32_t>(profile.timeout_ms)) {
    finish(State::Finished, "Time limit reached");
    return true;
  }

  const double error = profile.target - actual;

  const bool small = settled(run.small_since, error, g.small_error,
                             g.small_error_timeout, now);

  const bool large = settled(run.large_since, error, g.large_error,
                             g.large_error_timeout, now);

  if (small || large) {
    finish(State::Finished, "Within tolerance");
    return true;
  }

  const double raw = run.pid->update(static_cast<float>(error));

  if (!std::isfinite(raw)) {
    finish(State::Cancelled, "Invalid PID output");
    return true;
  }

  const double output = std::clamp(raw, -output_limit, output_limit);

  run.last_output = output;

  // Recheck authorization immediately before writing motor commands.
  if (stop_requested.load() || !practiceAllowed()) {
    finish(State::Cancelled, "Stopped");
    return true;
  }

  const int command = static_cast<int>(std::lround(output));

  if (command == 0) {
    stopDrive();
  } else {
    robot::left_motors.move(command);
    robot::right_motors.move(lateral ? command : -command);
  }

  return true;
}

} // namespace pid_tuner