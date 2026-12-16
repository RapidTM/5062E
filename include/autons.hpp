#pragma once

namespace autons {
void allianceGoal();
void skills();
void motionTest();

extern const double conv_factor;

double cdegToInches(const int cdeg);
double inchesToCdeg(const double inches);

void liftMoveTo(const double height, const int speed = 100,
                const double cushion_distance = 1,
                const int cushion_speed = 25);

void turnToMoveTo(const float x, const float y, const int turn_timeout,
                  const int move_timeout, const int max_speed,
                  const bool forward = 1);
} // namespace autons
