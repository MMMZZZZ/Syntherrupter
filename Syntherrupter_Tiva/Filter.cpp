/*
 * Filter.cpp
 *
 *  Created on: 29.03.2020
 *      Author: Max Zuidberg
 */


#include <Filter.h>


Filter::Filter()
{
    this->value = 0.0f;
    this->minTimestepUS = 1000.0f;
}

Filter::~Filter()
{

}

void Filter::setTarget(float target, bool force)
{
    // NaN or infinity would never leave the filter again.
    if (!std::isfinite(target))
    {
        return;
    }
    if (target < 0.0f)
    {
        target = 0.0f;
    }
    if (force)
    {
        value = target;
        speed = 0.0f;
    }
    if (this->target != target)
    {
        this->target = target;
        if (targetReached)
        {
            // Start of a new ramp. Don't count the idle time before it.
            lastTimeUS    = System::getSystemTimeUS();
            targetReached = false;
        }
    }
}

float Filter::getFiltered()
{
    /*
     * S-curve like in motion control: the speed changes with limited
     * acceleration and never gets too high to brake in time for the target.
     */
    if (!targetReached)
    {
        uint32_t currentTimeUS = System::getSystemTimeUS();
        float timestep = currentTimeUS - lastTimeUS;

        if (timestep > minTimestepUS)
        {
            lastTimeUS = currentTimeUS;
            timestep /= 1000000.0f;

            float distance = target - value;
            if (distance * speed < 0.0f)
            {
                // Target is behind us. There's no inertia; just turn around.
                speed = 0.0f;
            }

            // Highest speed that still allows to stop at the target: v^2 = 2*a*d
            float newSpeed = Branchless::min(*maxSpeed, std::sqrt(2.0f * *maxAccel * std::abs(distance)));
            newSpeed = (distance >= 0.0f) ? newSpeed : -newSpeed;

            // Approach that speed with limited acceleration.
            float maxChange = *maxAccel * timestep;
            speed += Branchless::max(-maxChange, Branchless::min(maxChange, newSpeed - speed));

            if (std::abs(distance) <= std::abs(speed) * timestep)
            {
                value = target;
                speed = 0.0f;
                targetReached = true;
            }
            else
            {
                value += speed * timestep;
            }
        }
    }

    return value;
}

