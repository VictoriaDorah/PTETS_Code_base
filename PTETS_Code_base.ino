#include <Arduino.h>
#include "include/config.h"
#include "include/adc_input.h"
#include "include/power_mapping.h"
#include "include/pwm_control.h"

// Pot -> ADC -> TDP -> per-heater power -> PWM duty (Table II.I-1)
//   ADC 0 / 1024 / 2048 / 3071 / 4095
//   TDP 0 / 80 / 160 / 240 / 320 W   (per heater = TDP / 8)
//   Duty 0 / 25 / 50 / 75 / 100 %

static const uint32_t LOOP_PERIOD_MS  = 50;
static const uint32_t PRINT_PERIOD_MS = 500;

void setup() {
  Serial.begin(115200);
  initializePWM();   // first: relay + heaters forced off
  initializeADC();
  Serial.println("PTETS: TDP control up");
}

void loop() {
  static uint32_t lastPrint = 0;

  int   adc     = readPotentiometer();
  float tdp     = mapADCtoTDP(adc);
  float heaterW = calculateHeaterPower(tdp);
  int   dutyPct = mapTDPtoDutyPercent(tdp);

  setHeaterDuty(dutyPct);

  uint32_t now = millis();
  if (now - lastPrint >= PRINT_PERIOD_MS) {
    lastPrint = now;
    Serial.printf("ADC=%4d  TDP=%5.1f W  Heater=%4.1f W  Duty=%3d%%\n",
                  adc, tdp, heaterW, dutyPct);
  }

  delay(LOOP_PERIOD_MS);
}
