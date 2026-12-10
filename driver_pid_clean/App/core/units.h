/**
 * @file    units.h
 * @brief   Speed unit conversions: rpm <-> rad/s.
 *
 * Pure C, no state, reentrant. Callable from ISR or main.
 */
#ifndef UNITS_H
#define UNITS_H

/** rad/s per rpm: 2*pi/60 [calculated]. */
static const float rpmARad = 2.0f * 3.14159265358979f / 60.0f;

static inline float units_rpm_to_rad_s(float rpm)
{
    return rpm * rpmARad;
}

static inline float units_rad_s_to_rpm(float omega)
{
    return omega / rpmARad;
}

#endif /* UNITS_H */
