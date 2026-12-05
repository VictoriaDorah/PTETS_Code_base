#include <Arduino.h>
#include "include/config.h"
#include "include/adc_input.h"
#include "include/power_mapping.h"
#include "include/pwm_control.h"
#include "include/temp_sensor.h"
#include "include/ota_update.h"

// Pot -> ADC -> TDP -> per-heater power -> PWM duty (Table II.I-1)
//   ADC 0 / 1024 / 2048 / 3071 / 4095
//   TDP 0 / 80 / 160 / 240 / 320 W   (per heater = TDP / 8)
//   Duty 0 / 25 / 50 / 75 / 100 %

static const uint32_t LOOP_PERIOD_MS  = 50;
static const uint32_t PRINT_PERIOD_MS = 500;

static bool  tempSensorOk = false;
static float ambientC     = NAN;

// Every change to tempSensorOk goes through here so it always shows in the log
static void setTempSensorOk(bool ok, const char* reason) {
  if (ok != tempSensorOk) {
    Serial.printf("TEMP: tempSensorOk %s -> %s (%s)\n",
                  tempSensorOk ? "true" : "false", ok ? "true" : "false", reason);
  }
  tempSensorOk = ok;
}

void setup() {
  Serial.begin(115200);
  initializePWM();   // first: relay + heaters forced off
  initializeADC();
  Serial.println("TEMP: boot probe (re-probes every few seconds if this fails)");
  setTempSensorOk(initializeTempSensor(), "boot probe");
  initializeOTA();
  Serial.println("PTETS: TDP control up");
}

void loop() {
  static uint32_t lastPrint    = 0;
  static uint32_t lastTempRead  = 0;
  static uint32_t lastTempRetry = 0;
  static uint8_t  tempFails     = 0;

  handleOTA();

  int   adc     = readPotentiometer();
  float tdp     = mapADCtoTDP(adc);
  float heaterW = calculateHeaterPower(tdp);
  int   dutyPct = mapTDPtoDutyPercent(tdp);

  setHeaterDuty(dutyPct);

  uint32_t now = millis();

  if (tempSensorOk && now - lastTempRead >= TEMP_READ_PERIOD_MS) {
    lastTempRead = now;
    float t;
    if (readAmbientTemp(&t)) {
      ambientC = t;
      tempFails = 0;
    } else {
      ambientC = NAN;   // stale reading is worse than none
      Serial.printf("TEMP: read fail %u/%d\n", tempFails + 1, TEMP_MAX_READ_FAILS);
      if (++tempFails >= TEMP_MAX_READ_FAILS) {
        setTempSensorOk(false, "too many failed reads");
        tempFails = 0;
        lastTempRetry = now;   // next probe after TEMP_RETRY_PERIOD_MS
      }
    }
  } else if (!tempSensorOk && now - lastTempRetry >= TEMP_RETRY_PERIOD_MS) {
    lastTempRetry = now;
    setTempSensorOk(initializeTempSensor(), "re-probe");
  }

  if (now - lastPrint >= PRINT_PERIOD_MS) {
    lastPrint = now;
    char tempState[24];
    if (tempSensorOk) {
      snprintf(tempState, sizeof(tempState), "OK@0x%02X", tempSensorAddress());
    } else {
      uint32_t since = now - lastTempRetry;
      uint32_t wait  = since >= TEMP_RETRY_PERIOD_MS ? 0 : (TEMP_RETRY_PERIOD_MS - since) / 1000;
      snprintf(tempState, sizeof(tempState), "MISSING probe in %lus", (unsigned long)wait);
    }
    Serial.printf("ADC=%4d  TDP=%5.1f W  Heater=%4.1f W  Duty=%3d%%  Ambient=%6.2f C  Temp=%s%s\n",
                  adc, tdp, heaterW, dutyPct, ambientC, tempState,
                  tempAlertActive() ? "  [TEMP ALERT]" : "");
  }

  delay(LOOP_PERIOD_MS);
}
