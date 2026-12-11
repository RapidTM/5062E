#include "comp.hpp"
#include "lemlib/api.hpp" // IWYU pragma: keep

namespace robot {
// controller
pros::Controller controller(pros::E_CONTROLLER_MASTER);

// motor groups
pros::MotorGroup left_motors(
    {-11, 12, -13},
    pros::MotorGearset::blue); // left motor group - ports 5
                               // (reversed), 20 (reversed), 7 (reversed)
pros::MotorGroup right_motors(
    {18, -19, 20},
    pros::MotorGearset::blue); // right motor group - ports 10, 16, 18

pros::MotorGroup lift(
    {-5, -6, 7},
    pros::MotorGearset::green); // lift motor group - ports 5, 6 (reversed), 7

pros::adi::DigitalOut claw({8, 'A'},
                           false); // claw piston - smart port 8, ADI port A

// extra encoder on lift - port 4
pros::Rotation lift_enc(-4);

// Inertial Sensor on port 1
pros::Imu imu(10);

    // tracking wheels
    // horizontal tracking wheel encoder. Rotation sensor, port 11, not reversed
    pros::Rotation horizontalEnc(-14);
    // vertical tracking wheel encoder. Rotation sensor, port 12, not reversed
    pros::Rotation verticalEnc(15);
    // horizontal tracking wheel. 2.75" diameter, 5.75" offset, front of the robot
    // (positive)
    lemlib::TrackingWheel horizontal(&horizontalEnc, 1.98,
                                    .5);
    // vertical tracking wheel. 2.75" diameter, 2.5" offset, left of the robot
    // (negative)
    lemlib::TrackingWheel vertical(&verticalEnc, 1.98, -.5);

// drivetrain settings
lemlib::Drivetrain drivetrain(
    &left_motors,               // left motor group
    &right_motors,              // right motor group
    10.75,                      // 10 inch track width
    lemlib::Omniwheel::NEW_325, // using new 3.25" omnis
    450,                        // drivetrain rpm is 450
    2 // horizontal drift is 2. If we had traction wheels, it would have been 8
);

    // lateral motion controller
    // Modify in pid_tuner.cpp
    lemlib::ControllerSettings
        linearController(4.400,  // proportional gain (kP)
                        0.250,   // integral gain (kI)
                        2.860,   // derivative gain (kD)
                        3,   // anti windup
                        .2,   // small error range, in inches
                        300, // small error range timeout, in milliseconds
                        .5,   // large error range, in inches
                        600, // large error range timeout, in milliseconds
                        20   // maximum acceleration (slew)
        );

    // angular motion controller
    lemlib::ControllerSettings
        angularController(1.200,   // proportional gain (kP)
                        0.400,  // integral gain (kI)
                        8.000,  // derivative gain (kD)
                        3,   // anti windup
                        .5,   // small error range, in degrees
                        200, // small error range timeout, in milliseconds
                        3,   // large error range, in degrees
                        500, // large error range timeout, in milliseconds
                        5    // maximum acceleration (slew)
        );

// sensors for odometry
lemlib::OdomSensors sensors(&vertical, // vertical tracking wheel
                            nullptr,   // vertical tracking wheel 2, set to
                                       // nullptr as we don't have a second one
                            &horizontal, // horizontal tracking wheel
                            nullptr,     // horizontal tracking wheel 2, set to
                                     // nullptr as we don't have a second one
                            &imu // inertial sensor
);

// input curve for throttle input during driver control
lemlib::ExpoDriveCurve
    throttle_curve(3,    // joystick deadband out of 127
                   10,   // minimum output where drivetrain will move out of 127
                   1.019 // expo curve gain
    );

// input curve for steer input during driver control
lemlib::ExpoDriveCurve
    steer_curve(3,    // joystick deadband out of 127
                10,   // minimum output where drivetrain will move out of 127
                1.019 // expo curve gain
    );

// create the chassis
lemlib::Chassis chassis(drivetrain, linear_pid, angluar_pid, sensors,
                        &throttle_curve, &steer_curve);

// Create and enable drivetrain initially
void init() {
  chassis.calibrate(); // Set zero
}

// Checks if the robot is safe to move automatically.
// Allow motion only when robot is disabled and not in an active field or auton
// mode.
bool clearedToMove() {
  return !pros::competition::is_disabled() &&
         (pros::competition::is_connected() ||
          pros::competition::is_autonomous());
}
} // namespace robot