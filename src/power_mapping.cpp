
#include "../include/power_mapping.h"
#include "../include/config.h"

// ADC counts per 25% step: 4096 / 4 = 1024
static const int ADC_STEP = (ADC_MAX_VALUE + 1) / PWM_NUM_STEPS;

// Last accepted step, used for hysteresis
static int lastStep = 0;

// Convert ADC reading into desired TDP
//   ADC 0 / 1024 / 2048 / 3071 / 4095  ->  0 / 80 / 160 / 240 / 320 W
float mapADCtoTDP(int adcValue) {

    if (adcValue < 0) adcValue = 0;
    if (adcValue > ADC_MAX_VALUE) adcValue = ADC_MAX_VALUE;

    // Snap to nearest step (floor would never reach 100% at 4095)
    int step = (adcValue + ADC_STEP / 2) / ADC_STEP;
    if (step > PWM_NUM_STEPS) step = PWM_NUM_STEPS;

    // Hysteresis: only move once clearly past the boundary
    if (step > lastStep) {
        int boundary = lastStep * ADC_STEP + ADC_STEP / 2;
        if (adcValue < boundary + ADC_HYSTERESIS) step = lastStep;
    } else if (step < lastStep) {
        int boundary = (lastStep - 1) * ADC_STEP + ADC_STEP / 2;
        if (adcValue + ADC_HYSTERESIS > boundary) step = lastStep;
    }
    lastStep = step;

    return MIN_TDP_WATTS + (float)step * (MAX_TDP_WATTS - MIN_TDP_WATTS) / PWM_NUM_STEPS;
}

// Calculate power per heater
float calculateHeaterPower(float tdp) { // thermal design power (total power)
    return tdp / NUM_HEATERS;
}

// Map TDP to PWM duty (%), in PWM_STEP_PERCENT increments
int mapTDPtoDutyPercent(float tdp) {
    float frac = (tdp - MIN_TDP_WATTS) / (MAX_TDP_WATTS - MIN_TDP_WATTS);
    if (frac < 0.0f) frac = 0.0f;
    if (frac > 1.0f) frac = 1.0f;
    int step = (int)(frac * PWM_NUM_STEPS + 0.5f);
    return step * PWM_STEP_PERCENT;
}
