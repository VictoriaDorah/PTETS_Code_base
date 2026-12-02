#include <Arduino.h>
#include "../include/adc_input.h"
#include "../include/config.h"
#include "../include/esp32_rtu_pins.h"

// Initialize ADC configuration
void initializeADC() {
    analogReadResolution(ADC_RESOLUTION_BITS);
    analogSetPinAttenuation(PIN_IN_UI_POT0, ADC_11db);  // ~0-3.3V full scale
    pinMode(PIN_IN_UI_POT0, INPUT);
}

// Read potentiometer (averaged raw ADC, 0..ADC_MAX_VALUE)
int readPotentiometer() {
    uint32_t sum = 0;
    for (int i = 0; i < ADC_SAMPLES; i++) {
        sum += analogRead(PIN_IN_UI_POT0);
    }
    return (int)(sum / ADC_SAMPLES);
}
