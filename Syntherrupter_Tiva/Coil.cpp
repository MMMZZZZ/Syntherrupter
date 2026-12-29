/*
 * Coil.cpp
 *
 *  Created on: 25.04.2020
 *      Author: Max Zuidberg
 */

#include <Coil.h>


Coil Coil::allCoils[COIL_COUNT];
constexpr void (*Coil::allISRs[6])(void);
uint32_t* Coil::bufferDurationUS;


Coil::Coil()
{
    // TODO Auto-generated constructor stub
}

Coil::~Coil()
{
    // TODO Auto-generated destructor stub
}

void Coil::init(uint32_t coilNum)
{
    num = coilNum;
    out.init(num, allISRs[num]);
    simple.init(&toneList);
    midi.init(num, &toneList);
    lightsaber.setCoilNum(num);
    lightsaber.setTonelist(&toneList);

    // Correctly apply the settings already loaded by EEPROMSettings
    setMaxDutyPerm(*maxDutyPerm);
    // Buffer duration and min offtime first because they limit the max ontime.
    // yeah the next one is static (thus needs to run only once)
    // buuut having it here is easier and doesn't hurt.
    setBufferDurationUS(*bufferDurationUS);
    setMinOfftimeUS(*minOfftimeUS);
    setMaxOntimeUS(*maxOntimeUS);
    setMinOntimeUS(*minOntimeUS);
}

void Coil::setMaxDutyPerm(uint32_t dutyPerm)
{
    toneList.setMaxDuty(dutyPerm / 1000.0f);
    *(this->maxDutyPerm) = dutyPerm;
}

void Coil::setMaxOntimeUS(uint32_t ontimeUS)
{
    // Ontime and min offtime have to fit into the buffer (see Coil.h).
    uint32_t limitUS = *bufferDurationUS - Branchless::min(*minOfftimeUS, *bufferDurationUS);
    ontimeUS = Branchless::min(ontimeUS, limitUS);

    out.setMaxOntimeUS(ontimeUS);
    toneList.setMaxOntimeUS(ontimeUS);
    *(this->maxOntimeUS) = ontimeUS;
}

void Coil::setMinOfftimeUS(uint32_t offtimeUS)
{
    *minOfftimeUS = Branchless::min(offtimeUS, MAX_MIN_OFFTIME_US);
    // Reduce the max ontime if it's too long for the new offtime (see Coil.h).
    setMaxOntimeUS(*maxOntimeUS);
}

void Coil::setMinOntimeUS(uint32_t ontimeUS)
{
    toneList.setMinOntimeUS(ontimeUS);
    *(this->minOntimeUS) = ontimeUS;
}

void Coil::setBufferDurationUS(uint32_t bufferDurationUS)
{
    *Coil::bufferDurationUS = Branchless::max(bufferDurationUS, MIN_BUFFER_DURATION_US);
    Output::setMaxPeriodUS(Branchless::min((*Coil::bufferDurationUS) / 2u, 1000u));
    for (uint32_t coil = 0; coil < COIL_COUNT; coil++)
    {
        // Reduce the max ontime if it's too long for the new buffer (see Coil.h).
        allCoils[coil].setMaxOntimeUS(*allCoils[coil].maxOntimeUS);
    }
}

void Coil::updateData()
{
    /*
     * Not time critical updates.
     */

    simple.updateToneList();
    midi.updateToneList();
    lightsaber.updateTonelist();
}

void Coil::updateOutput()
{
    // Start counting at the end of the running signal. That's when the next ontime
    // may start, and it needs the full buffer duration (see Coil.h).
    uint32_t currentWindowUS = out.lastFiredUS + out.lastLoadUS + *bufferDurationUS;
    if (readyForNextUS < currentWindowUS || !out.isActive())
    {
        // Load all pulses for this output. They'll be unsorted
        uint32_t pulseCount = toneList.getOntimesUS(pulses, PULSES_SIZE, readyForNextUS, currentWindowUS);
        if (!pulseCount)
        {
            pulses[0].timeUS = currentWindowUS;
            pulses[0].ontimeUS = 0;
            pulseCount = 1;
        }
        if (pulseCount >= 2)
        {
            // Bring all pulses in chronological order.
            for (int32_t i = pulseCount - 1; i >= 0; i--)
            {
                for (int32_t j = 0; j < i; j++)
                {
                    if (pulses[j].timeUS > pulses[i].timeUS)
                    {
                        auto t = pulses[j].timeUS;
                        pulses[j].timeUS = pulses[i].timeUS;
                        pulses[i].timeUS = t;
                        auto o = pulses[j].ontimeUS;
                        pulses[j].ontimeUS = pulses[i].ontimeUS;
                        pulses[i].ontimeUS = o;
                    }
                }
            }
        }
        for (uint32_t i = 0; i < pulseCount; i++)
        {
            Pulse& pulse = pulses[i];
            uint32_t ontimeBudgetUS = *maxOntimeUS;
            if (pulse.timeUS < readyForNextUS)
            {
                // Ontime is too close to previous ontime; merge them together.
                // Actually, the merge happens in the Output class.
                // The merged pulse only gets what is left of the max ontime.
                ontimeBudgetUS -= Branchless::min(mergedOntimeUS, ontimeBudgetUS);
                // Because of the merge, no ontime offset is required (already
                // included in previous ontime).
                pulse.timeUS = lastOntimeEndUS;
                pulse.ontimeUS -= Branchless::min(*minOntimeUS, pulse.ontimeUS);
            }
            else
            {
                mergedOntimeUS = 0;
            }
            pulse.ontimeUS = Branchless::min(pulse.ontimeUS, ontimeBudgetUS);
            if (pulse.ontimeUS < Output::MIN_TIME_US)
            {
                // Too short for the Output class.
                pulse.ontimeUS = 0;
            }
            pulse.timeUS -= lastOntimeEndUS;
            // Drops the ontime if the previous one can't be extended anymore.
            out.addPulse(pulse);
            if (!pulse.timeUS && !pulse.ontimeUS)
            {
                // Nothing was added. Keep the min offtime of the previous pulse.
                continue;
            }
            mergedOntimeUS  += pulse.ontimeUS;
            lastOntimeEndUS += pulse.timeUS + pulse.ontimeUS;
            // Add the min offtime only after actual ontimes. Otherwise it is only
            // a source of jitter.
            readyForNextUS = lastOntimeEndUS + *minOfftimeUS * (pulse.ontimeUS > 0);
        }
    }
    // Prevent overflow issues. Once the smallest variable is above a
    // threshold, all of them are "reset" by substracting that offset.
    static constexpr uint32_t OVERFLOW_THRESHOLD_US = 1 << 30;
    if (out.lastFiredUS > 2 * OVERFLOW_THRESHOLD_US)
    {
        out.lastFiredUS -= OVERFLOW_THRESHOLD_US;
        readyForNextUS  -= OVERFLOW_THRESHOLD_US;
        lastOntimeEndUS -= OVERFLOW_THRESHOLD_US;
        toneList.applyTimeOffsetUS(OVERFLOW_THRESHOLD_US);
    }
}
