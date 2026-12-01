#pragma once
#include <array>
#include <cstddef>
#include <cstdint>

namespace pid_tuner {
enum class Controller { Lateral, Angular, Lift };
enum class Gain { kP, kI, kD };
struct Settings {
  double kP, kI, kD;
  double windupRange, smallError;
  int smallErrorTimeout;
  double largeError;
  int largeErrorTimeout;
  double slew;
};
struct Profile {
  Settings gains;
  double target;
  int timeoutMs;
  bool defaultsKnown;
};
constexpr std::size_t responsePointCount = 101;
struct Sample { uint32_t timeMs; double target; double actual; };
struct Response {
  std::array<Sample, responsePointCount> samples{};
  std::size_t count = 0;
  double target = 0;
  int timeoutMs = 0;
  bool running = false;
};
void init();
Controller selectedController();
bool selectController(std::size_t index);
const Profile& edited();
const Profile& saved();
const Profile& defaults();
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
const char* statusText();
// Snapshot of published samples. Read from the LVGL task only.
Response response();
} // namespace pid_tuner
