/*
 * Filter.h
 *
 *  Created on: 29.03.2020
 *      Author: Max Zuidberg
 */

#ifndef FILTER_H_
#define FILTER_H_


#include <stdint.h>
#include <stdbool.h>
#include <cmath>
#include "Branchless.h"
#include "System.h"


class Filter
{
public:
    Filter();
    virtual ~Filter();
    void setTarget(float target, bool force = false);
    float getFiltered();
    float getTarget()
    {
        return target;
    }
    // Limited to MIN_SPEED...MAX_SPEED. NaN and infinity are ignored.
    void setMaxSpeed(float speed)
    {
        if (std::isfinite(speed))
        {
            *maxSpeed = Branchless::max(MIN_SPEED, Branchless::min(MAX_SPEED, speed));
        }
    }
    float getMaxSpeed()
    {
        return *maxSpeed;
    }
    // Limited to MIN_ACCEL...MAX_ACCEL. NaN and infinity are ignored.
    void setMaxAccel(float accel)
    {
        if (std::isfinite(accel))
        {
            *maxAccel = Branchless::max(MIN_ACCEL, Branchless::min(MAX_ACCEL, accel));
        }
    }
    float getMaxAccel()
    {
        return *maxAccel;
    }
private:
    // Limits documented in the wiki, see SysEx commands 0x46-0x49.
    static constexpr float MIN_SPEED = 1.0f, MAX_SPEED = 1e6f; // per s
    static constexpr float MIN_ACCEL = 1.0f, MAX_ACCEL = 1e9f; // per s^2

    bool     targetReached = true;
    float    minTimestepUS = 0.0f;
    uint32_t lastTimeUS    = 0;
    float    value         = 0.0f;
    float    speed         = 0.0f;
    float    target        = 0.0f;

    // Actual memory (location) provided by EEPROMSettings
    float   *maxSpeed;
    float   *maxAccel;

    friend class EEPROMSettings;
};

#endif /* FILTER_H_ */
