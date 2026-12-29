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
        filteredOntimeUS.setTarget(ontimeUS, force);
    };
    void setDuty(float duty, bool force = false)
    {
        float ontimeUS = duty * 1e6f / frequency;
        filteredOntimeUS.setTarget(ontimeUS, force);
    };
    void setFrequency(float freq, bool force = false)
    {
        frequency = freq;
        filteredFrequency.setTarget(freq, force);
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
private:
    // The period must stay well below the overflow of the 32bit timestamps
    // (see Coil::updateOutput). 0.001Hz = 1e9us < 2^30us.
    static constexpr float MIN_FREQUENCY = 0.001f;

    Filter filteredOntimeUS, filteredFrequency;
    ToneList* tonelist;
    Tone* tone;
    uint32_t updatePeriodUS = 10000, lastUpdateUS = 0;
    float frequency = 0.0f;
    static bool modeRunning;

    friend class EEPROMSettings;
};

#endif /* SIMPLE_H_ */
