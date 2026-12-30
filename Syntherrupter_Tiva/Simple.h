/*
 * Simple.h
 *
 *  Created on: 23.08.2020
 *      Author: Max Zuidberg
 */

#ifndef SIMPLE_H_
#define SIMPLE_H_


#include <stdint.h>
#include <stdbool.h>
#include "System.h"
#include "Filter.h"
#include "ToneList.h"


class Simple
{
public:
    Simple();
    virtual ~Simple();
    void init(ToneList* tonelist, uint32_t updatePeriodUS = 10000);
    void updateToneList();
    static void setRunning(bool run)
    {
        modeRunning = run;
    };
    static bool getRunning()
    {
        return modeRunning;
    };
    void setOntimeUS(float ontimeUS, bool force = false)
    {
        // Keep this ontime when the BPS changes.
        dutyToKeep = 0.0f;
        filteredOntimeUS.setTarget(ontimeUS, force);
    };
    void setDuty(float duty, bool force = false)
    {
        float freq     = filteredFrequency.getTarget();
        float ontimeUS = 0.0f;
        if (freq >= MIN_FREQUENCY)
        {
            ontimeUS = duty * 1e6f / freq;
        }
        filteredOntimeUS.setTarget(ontimeUS, force);
        // Keep this duty when the BPS changes.
        dutyToKeep = duty;
    };
    void setFrequency(float freq, bool force = false)
    {
        filteredFrequency.setTarget(freq, force);
        if (dutyToKeep > 0.0f)
        {
            // Duty was set last: recalculate the ontime.
            setDuty(dutyToKeep, force);
        }
    };
    float getDuty()
    {
        return filteredOntimeUS.getTarget() * filteredFrequency.getTarget() / 1e6f;
    };
    float getOntimeUS()
    {
        return filteredOntimeUS.getTarget();
    };
    float getFrequency()
    {
        return filteredFrequency.getTarget();
    };

    // Speed and acceleration limits of the ramps, see Filter.h.
    void setOntimeRampSpeed(float speed)
    {
        filteredOntimeUS.setMaxSpeed(speed);
    };
    float getOntimeRampSpeed()
    {
        return filteredOntimeUS.getMaxSpeed();
    };
    void setOntimeRampAccel(float accel)
    {
        filteredOntimeUS.setMaxAccel(accel);
    };
    float getOntimeRampAccel()
    {
        return filteredOntimeUS.getMaxAccel();
    };
    void setFrequencyRampSpeed(float speed)
    {
        filteredFrequency.setMaxSpeed(speed);
    };
    float getFrequencyRampSpeed()
    {
        return filteredFrequency.getMaxSpeed();
    };
    void setFrequencyRampAccel(float accel)
    {
        filteredFrequency.setMaxAccel(accel);
    };
    float getFrequencyRampAccel()
    {
        return filteredFrequency.getMaxAccel();
    };
private:
    // The period must stay well below the overflow of the 32bit timestamps
    // (see Coil::updateOutput). 0.001Hz = 1e9us < 2^30us.
    static constexpr float MIN_FREQUENCY = 0.001f;

    Filter filteredOntimeUS, filteredFrequency;
    ToneList* tonelist;
    Tone* tone;
    uint32_t updatePeriodUS = 10000, lastUpdateUS = 0;
    // Like on the display, a BPS change keeps what was set last: the duty, or
    // the ontime if this is 0. Not the current duty, see getDuty() for that.
    float dutyToKeep = 0.0f;
    static bool modeRunning;

    friend class EEPROMSettings;
};

#endif /* SIMPLE_H_ */
