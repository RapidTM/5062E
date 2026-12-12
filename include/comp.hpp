#include "lemlib/api.hpp" // IWYU pragma: keep
#include "ui/logic/pid_tuner.hpp"
#pragma once

/**
 * List all robot objects that may be used outside of 'init.cpp'
 */
namespace robot {
void init();
void auton();
void opcontrol();

extern bool claw_state;

extern pros::Controller controller;

extern pros::MotorGroup left_motors;
extern pros::MotorGroup right_motors;
extern pros::MotorGroup lift;

extern pros::adi::DigitalOut claw;

extern pros::Rotation lift_enc;

extern lemlib::Chassis chassis;

extern lemlib::ControllerSettings linear_pid;
extern lemlib::ControllerSettings angular_pid;

bool notClearedToMove();
double cdegToInches(const int cdeg);
double inchesToCdeg(const double inches);
} // namespace robot

namespace error {}

namespace safety {}