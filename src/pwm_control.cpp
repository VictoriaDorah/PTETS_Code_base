#include <Arduino.h>
#include "driver/ledc.h"
#include "../include/pwm_control.h"
#include "../include/config.h"
#include "../include/esp32_rtu_pins.h"

// 4 phases x 2 heaters, each phase offset by 1/4 period (90 deg).
// All 8 channels share ONE LEDC timer so offsets are locked to the same counter.
// Arduino's ledc wrappers can spread channels across timers (random relative
// phase) and don't expose hpoint, so this uses the ESP-IDF driver directly.
//
// At 25/50/75% duty exactly 1/2/3 phases are on at any instant, so the rail
// sees a flat load instead of 0 <-> full-TDP every cycle.

static const uint32_t PWM_PERIOD_CNT = 1UL << PWM_RESOLUTION;      // 1024
static const uint32_t PHASE_OFFSET   = PWM_PERIOD_CNT / NUM_PHASES; // 256

#ifdef SOC_LEDC_SUPPORT_HS_MODE
static const ledc_mode_t PWM_SPEED_MODE = LEDC_HIGH_SPEED_MODE;
#else
static const ledc_mode_t PWM_SPEED_MODE = LEDC_LOW_SPEED_MODE;
#endif
static const ledc_timer_t PWM_TIMER = LEDC_TIMER_0;

static const uint8_t PWM_PINS[NUM_HEATERS] = { // assigning pins to 
    PIN_OUT_PWM0, PIN_OUT_PWM1, PIN_OUT_PWM2, PIN_OUT_PWM3,
    PIN_OUT_PWM4, PIN_OUT_PWM5, PIN_OUT_PWM6, PIN_OUT_PWM7
};

// Heater i -> phase i / 2  (PWM0+1 = phase 0, PWM2+3 = phase 1, ...)
static uint32_t heaterPhase(int idx) { return idx / HEATERS_PER_PHASE; } 

#if RELAY_ACTIVE_LOW
static const uint8_t RELAY_LOAD_ON  = LOW;
static const uint8_t RELAY_LOAD_OFF = HIGH;
#else
static const uint8_t RELAY_LOAD_ON  = HIGH;
static const uint8_t RELAY_LOAD_OFF = LOW;
#endif

static void writeChannel(int idx, uint32_t duty) {
    // 0% and 100% have no edges; pin hpoint to 0 to avoid a wrap glitch at full duty
    uint32_t hpoint = (duty == 0 || duty >= PWM_PERIOD_CNT) ? 0
                                                            : heaterPhase(idx) * PHASE_OFFSET;
    ledc_set_duty_with_hpoint(PWM_SPEED_MODE, (ledc_channel_t)idx, duty, hpoint);
    ledc_update_duty(PWM_SPEED_MODE, (ledc_channel_t)idx);
}

void initializePWM() {
    // Load relay off before anything touches the heaters.
    // Latch the level before enabling the output so the pin never glitches
    // to the "load on" state.
    digitalWrite(PIN_OUT_LOAD_SW, RELAY_LOAD_OFF);
    pinMode(PIN_OUT_LOAD_SW, OUTPUT);
    digitalWrite(PIN_OUT_LOAD_SW, RELAY_LOAD_OFF);

    ledc_timer_config_t t = {};
    t.speed_mode      = PWM_SPEED_MODE;
    t.duty_resolution = (ledc_timer_bit_t)PWM_RESOLUTION;
    t.timer_num       = PWM_TIMER;
    t.freq_hz         = PWM_FREQUENCY;
    t.clk_cfg         = LEDC_AUTO_CLK;
    ESP_ERROR_CHECK(ledc_timer_config(&t));

    for (int i = 0; i < NUM_HEATERS; i++) {
        ledc_channel_config_t c = {};
        c.gpio_num   = PWM_PINS[i];
        c.speed_mode = PWM_SPEED_MODE;
        c.channel    = (ledc_channel_t)i;
        c.intr_type  = LEDC_INTR_DISABLE;
        c.timer_sel  = PWM_TIMER;
        c.duty       = 0;
        c.hpoint     = heaterPhase(i) * PHASE_OFFSET;
        ESP_ERROR_CHECK(ledc_channel_config(&c));
    }
}

void setHeaterDuty(int dutyPercent) {
    if (dutyPercent < 0) dutyPercent = 0;
    if (dutyPercent > 100) dutyPercent = 100;

    // 100% = 2^res counts (LEDC allows this for true full-on)
    uint32_t raw = PWM_PERIOD_CNT * (uint32_t)dutyPercent / 100;
    for (int i = 0; i < NUM_HEATERS; i++) {
        writeChannel(i, raw);
    }

    // Kill the load relay at 0% so heaters are hard-off, not just gated
    digitalWrite(PIN_OUT_LOAD_SW, dutyPercent > 0 ? RELAY_LOAD_ON : RELAY_LOAD_OFF);
}
