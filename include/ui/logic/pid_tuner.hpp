#pragma once
#include <array>
#include <cstddef>
#include <cstdint>

namespace pid_tuner {
enum class Controller { Lateral, Angular, Lift };
enum class Gain { kP, kI, kD };
struct Settings {
  double kP, kI, kD;
  double windup_range, small_error;
  int small_error_timeout;
  double large_error;
  int large_error_timeout;
  double slew;
};
struct Profile {
  Settings gains;
  double target;
  int timeout_ms;
  bool defaults_known;
};
constexpr std::size_t response_point_count = 101;
struct Sample {
  uint32_t time_ms;
  double target;
  double actual;
};
struct Response {
  std::array<Sample, response_point_count> samples{};
  std::size_t count = 0;
  double target = 0;
  int timeout_ms = 0;
  bool running = false;
};
void init();
Controller selectedController();
bool selectController(std::size_t index);
const Profile &edited();
const Profile &saved();
const Profile &defaults();
double increment();
void cycleIncrement();
void adjust(Gain gain, int direction);
void reset();
void save();
bool requestTest();
void requestStop();
bool motionBusy();
void beginDriverControl();
bool serviceMotion();
void abortMotionTest();
const char *statusText();
// Snapshot of published samples. Read from the LVGL task only.
Response response();
} // namespace pid_tuner
