/**
 * @file    units.h
 * @brief   Speed unit conversions: rpm <-> rad/s.
 *
 * Pure C, no state, reentrant. Callable from ISR or main.
 */
#ifndef UNITS_H
#define UNITS_H

/** rad/s per rpm: 2*pi/60 [calculated]. */
#define UNITS_RPM_TO_RAD_S (2.0f * 3.14159265358979f / 60.0f)

static inline float units_rpm_to_rad_s(float speed_rpm)
{
    return speed_rpm * UNITS_RPM_TO_RAD_S;
}

static inline float units_rad_s_to_rpm(float speed_rad_s)
{
    return speed_rad_s / UNITS_RPM_TO_RAD_S;
}

#endif /* UNITS_H */
