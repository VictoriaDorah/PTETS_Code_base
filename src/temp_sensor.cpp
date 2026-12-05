#include <Arduino.h>
#include <Wire.h>
#include "../include/temp_sensor.h"
#include "../include/config.h"
#include "../include/esp32_rtu_pins.h"

// MCP9808 registers
static const uint8_t REG_AMBIENT_TEMP = 0x05;
static const uint8_t REG_MANUF_ID     = 0x06;
static const uint8_t REG_DEVICE_ID    = 0x07;
static const uint8_t REG_RESOLUTION   = 0x08;

static const uint16_t MCP9808_MANUF_ID  = 0x0054;
static const uint8_t  MCP9808_DEVICE_ID = 0x04;   // upper byte of REG_DEVICE_ID

static bool readReg16(uint8_t reg, uint16_t* out) {
    Wire.beginTransmission(I2C_ADDR_TEMPSENSE);
    Wire.write(reg);
    if (Wire.endTransmission(false) != 0) return false;   // repeated start
    if (Wire.requestFrom((uint8_t)I2C_ADDR_TEMPSENSE, (uint8_t)2) != 2) return false;
    uint8_t hi = Wire.read();
    uint8_t lo = Wire.read();
    *out = ((uint16_t)hi << 8) | lo;
    return true;
}

static bool writeReg8(uint8_t reg, uint8_t val) {
    Wire.beginTransmission(I2C_ADDR_TEMPSENSE);
    Wire.write(reg);
    Wire.write(val);
    return Wire.endTransmission() == 0;
}

bool initializeTempSensor() {
    // ALERT is open-drain; internal pullup in case the board has none
    pinMode(PIN_IN_TEMP_SENSE_ALERT, INPUT_PULLUP);

    Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);
    Wire.setClock(I2C_CLOCK_HZ);

    uint16_t manuf = 0, dev = 0;
    if (!readReg16(REG_MANUF_ID, &manuf) || !readReg16(REG_DEVICE_ID, &dev)) {
        Serial.println("TEMP: no response at I2C 0x18");
        return false;
    }
    if (manuf != MCP9808_MANUF_ID || (dev >> 8) != MCP9808_DEVICE_ID) {
        Serial.printf("TEMP: unexpected chip (manuf=0x%04X dev=0x%04X), not an MCP9808?\n",
                      manuf, dev);
        return false;
    }

    // 0x03 = 0.0625 C resolution (~250 ms per conversion)
    writeReg8(REG_RESOLUTION, 0x03);
    return true;
}

bool readAmbientTemp(float* outC) {
    uint16_t raw;
    if (!readReg16(REG_AMBIENT_TEMP, &raw)) return false;

    // Bits 15-13: limit flags, bit 12: sign, bits 11-0: temp in 1/16 C
    float t = (raw & 0x0FFF) / 16.0f;
    if (raw & 0x1000) t -= 256.0f;
    *outC = t;
    return true;
}

bool tempAlertActive() {
    return digitalRead(PIN_IN_TEMP_SENSE_ALERT) == LOW;
}
