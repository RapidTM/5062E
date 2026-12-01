#include <array>
#include <cstddef>
#include <cstdint>

#pragma once


// Define structures used in 'pid_tuner.cpp'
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

Controller selectedController();
bool selectController(std::size_t index);
bool motionBusy();
bool serviceMotion();
const Profile &edited();
const Profile &saved();
const Profile &defaults();
double increment();
void init();
void cycleIncrement();
void adjust(Gain gain, int direction);
void reset();       // restore last RAM-saved profile
void save();        // RAM only; does not apply to chassis
void requestTest(); // intentionally no motion
void requestStop();
void abortMotionTest();
const char *statusText();

// PID Graph
constexpr std::size_t responsePointCount = 101;

struct Sample {
  uint32_t timeMs;
  double target;
  double actual;
};

struct Response {
  std::array<Sample, responsePointCount> samples{};
  std::size_t count = 0;

  double target = 0.0;
  int timeoutMs = 0;

  bool running = false;
};

const Response &response();
void collectSample(uint32_t elapsedMs);
} // namespace pid_tuner
