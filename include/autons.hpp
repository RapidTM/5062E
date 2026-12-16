#pragma once

namespace autons {
void allianceGoal();
void skills();
void motionTest();

extern const double conv_factor;

double cdegToInches(const int cdeg);
double inchesToCdeg(const double inches);

void liftMoveTo(const double height, const int speed,
                const double cushion_distance, const int cushion_speed);

} // namespace autons
