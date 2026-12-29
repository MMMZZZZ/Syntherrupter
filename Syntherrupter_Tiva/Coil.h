/*
 * Coil.h
 *
 *  Created on: 25.04.2020
 *      Author: Max Zuidberg
 */

#ifndef COIL_H_
#define COIL_H_


#include <stdint.h>
#include <stdbool.h>
#include "InterrupterConfig.h"
#include "Output.h"
#include "ToneList.h"
#include "MIDI.h"
#include "Simple.h"
#include "LightSaber.h"


class Coil
{
public:
    // The buffer must always be longer than the min offtime, see setMaxOntimeUS.
    static constexpr uint32_t MAX_MIN_OFFTIME_US     = 1000;
    static constexpr uint32_t MIN_BUFFER_DURATION_US = 2000;

    Coil();
    virtual ~Coil();
    void init(uint32_t coilNum);
    void updateData();
    void setMaxDutyPerm(uint32_t dutyPerm);
    uint32_t getMaxDutyPerm()
    {
        return *maxDutyPerm;
    };

    /*
     * Max ontime, min offtime and buffer duration depend on each other:
     *     maxOntimeUS + minOfftimeUS <= bufferDurationUS
     * All pulses that could be merged into an ontime must be known before it
     * starts. Hence an ontime and its min offtime have to fit into the buffer.
     * setMaxOntimeUS enforces this by reducing the max ontime if necessary.
     * setMinOfftimeUS and setBufferDurationUS call it to apply the new limit.
     */
    void setMaxOntimeUS(uint32_t ontimeUS);
    uint32_t getMaxOntimeUS()
    {
        return *maxOntimeUS;
    };
    // Limited to MAX_MIN_OFFTIME_US. May reduce the max ontime, see setMaxOntimeUS.
    void setMinOfftimeUS(uint32_t offtimeUS);
    uint32_t getMinOfftimeUS()
    {
        return *minOfftimeUS;
    };
    void setMinOntimeUS(uint32_t ontimeUS);
    uint32_t getMinOntimeUS()
    {
        return *minOntimeUS;
    };
    void updateOutput();

    Output out;
    ToneList toneList;
    MIDI     midi;
    Simple   simple;
    LightSaber lightsaber;

    static Coil allCoils[COIL_COUNT];
    // At least MIN_BUFFER_DURATION_US. May reduce the max ontime of all coils,
    // see setMaxOntimeUS.
    static void setBufferDurationUS(uint32_t bufferTimeUS);
    static uint32_t getBufferDurationUS()
    {
        return *bufferDurationUS;
    };
    static void timer0ISR()
    {
        allCoils[0].out.ISR();
    };
    static void timer1ISR()
    {
        allCoils[1].out.ISR();
    };
    static void timer2ISR()
    {
        //GPIOPinWrite(GPIO_PORTM_BASE, GPIO_PIN_1, 0xff);
        allCoils[2].out.ISR();
        //GPIOPinWrite(GPIO_PORTM_BASE, GPIO_PIN_1, 0x00);
    };
    static void timer3ISR()
    {
        allCoils[3].out.ISR();
    };
    static void timer4ISR()
    {
        allCoils[4].out.ISR();
    };
    static void timer5ISR()
    {
        allCoils[5].out.ISR();
    };
    static constexpr void (*allISRs[6])(void) = {timer0ISR, timer1ISR, timer2ISR, timer3ISR, timer4ISR, timer5ISR};

private:
    uint32_t num =  0;
    uint32_t readyForNextUS =  0;
    uint32_t lastOntimeEndUS = 0;
    uint32_t mergedOntimeUS = 0;
    static constexpr uint32_t PULSES_SIZE = 512;
    uint32_t dataIndex = 0;
    Pulse pulses[PULSES_SIZE];

    // Actual memory (location) provided by EEPROMSettings
    uint32_t* minOntimeUS;
    uint32_t* minOfftimeUS;
    uint32_t* maxOntimeUS;
    uint32_t* maxDutyPerm;
    static uint32_t* bufferDurationUS;
    friend class EEPROMSettings;
};

#endif /* COIL_H_ */
