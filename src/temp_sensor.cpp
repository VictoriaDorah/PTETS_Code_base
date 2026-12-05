#include <Arduino.h>
#include <Wire.h>
#include "../include/temp_sensor.h"
#include "../include/config.h"
#include "../include/esp32_rtu_pins.h"

// MCP9808 (datasheet DS20005095B)
static const uint8_t REG_AMBIENT_TEMP = 0x05;
static const uint8_t REG_MANUF_ID     = 0x06;
static const uint8_t REG_DEVICE_ID    = 0x07;
static const uint8_t REG_RESOLUTION   = 0x08;

static const uint16_t MCP9808_MANUF_ID  = 0x0054;
static const uint8_t  MCP9808_DEVICE_ID = 0x04;   // upper byte of REG_DEVICE_ID

// Address is 0011 A2 A1 A0 -> 0x18..0x1F depending on how A2-A0 are strapped
static const uint8_t MCP9808_ADDR_MIN = 0x18;
static const uint8_t MCP9808_ADDR_MAX = 0x1F;

static uint8_t sensorAddr  = 0;      // 0 = not found yet
static bool    wireStarted = false;
static bool    scanPrinted = false;

static const char* i2cErrStr(uint8_t err) {
    switch (err) {
        case 0:  return "ok";
        case 1:  return "data too long";
        case 2:  return "NACK on address (nothing there)";
        case 3:  return "NACK on data";
        case 4:  return "bus error (stuck line / missing pullups?)";
        case 5:  return "timeout (stuck line / missing pullups?)";
        default: return "unknown";
    }
}

static bool readReg16(uint8_t addr, uint8_t reg, uint16_t* out) {
    Wire.beginTransmission(addr);
    Wire.write(reg);
    if (Wire.endTransmission(false) != 0) return false;   // repeated start
    if (Wire.requestFrom(addr, (uint8_t)2) != 2) return false;
    uint8_t hi = Wire.read();
    uint8_t lo = Wire.read();
    *out = ((uint16_t)hi << 8) | lo;
    return true;
}

static bool writeReg8(uint8_t addr, uint8_t reg, uint8_t val) {
    Wire.beginTransmission(addr);
    Wire.write(reg);
    Wire.write(val);
    return Wire.endTransmission() == 0;
}

// Returns true if an MCP9808 answers at addr with the right IDs
static bool probeMCP9808(uint8_t addr, bool verbose) {
    Wire.beginTransmission(addr);
    uint8_t err = Wire.endTransmission();
    if (err != 0) {
        if (verbose) Serial.printf("TEMP: 0x%02X -> %s\n", addr, i2cErrStr(err));
        return false;
    }

    uint16_t manuf = 0, dev = 0;
    if (!readReg16(addr, REG_MANUF_ID, &manuf) || !readReg16(addr, REG_DEVICE_ID, &dev)) {
        Serial.printf("TEMP: 0x%02X ACKed but ID read failed\n", addr);
        return false;
    }
    if (manuf != MCP9808_MANUF_ID || (dev >> 8) != MCP9808_DEVICE_ID) {
        Serial.printf("TEMP: 0x%02X is not an MCP9808 (manuf=0x%04X dev=0x%04X)\n",
                      addr, manuf, dev);
        return false;
    }
    return true;
}

// Lists every address that ACKs, so you can tell "bus dead" from "sensor missing"
static void scanBus() {
    Serial.print("TEMP: I2C scan on SDA=21 SCL=22:");
    int found = 0;
    for (uint8_t a = 0x08; a < 0x78; a++) {
        Wire.beginTransmission(a);
        if (Wire.endTransmission() == 0) {
            Serial.printf(" 0x%02X", a);
            found++;
        }
    }
    if (found == 0) Serial.print(" nothing (check pullups, SDA/SCL wiring, sensor power)");
    Serial.println();
}

bool initializeTempSensor() {
    if (!wireStarted) {
        // ALERT is open-drain; internal pullup in case the board has none
        pinMode(PIN_IN_TEMP_SENSE_ALERT, INPUT_PULLUP);
        Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);
        Wire.setClock(I2C_CLOCK_HZ);
        wireStarted = true;
    }

    // Expected address first, verbose so the error code shows up in the log
    uint8_t found = 0;
    if (probeMCP9808(I2C_ADDR_TEMPSENSE, true)) {
        found = I2C_ADDR_TEMPSENSE;
    } else {
        // Fall back to the other strap combinations (A2-A0 not all grounded)
        for (uint8_t a = MCP9808_ADDR_MIN; a <= MCP9808_ADDR_MAX; a++) {
            if (a == I2C_ADDR_TEMPSENSE) continue;
            if (probeMCP9808(a, false)) { found = a; break; }
        }
    }

    if (!found) {
        if (!scanPrinted) { scanBus(); scanPrinted = true; }
        Serial.printf("TEMP: MCP9808 not found, retrying every %d s\n", TEMP_RETRY_PERIOD_MS / 1000);
        sensorAddr = 0;
        return false;
    }

    if (found != I2C_ADDR_TEMPSENSE) {
        Serial.printf("TEMP: found MCP9808 at 0x%02X, not 0x%02X - check the A2/A1/A0 straps\n",
                      found, I2C_ADDR_TEMPSENSE);
    } else {
        Serial.printf("TEMP: MCP9808 OK at 0x%02X\n", found);
    }

    sensorAddr = found;
    // 0x03 = 0.0625 C resolution (~250 ms per conversion, power-up default)
    writeReg8(sensorAddr, REG_RESOLUTION, 0x03);
    return true;
}

bool readAmbientTemp(float* outC) {
    if (!sensorAddr) return false;
    uint16_t raw;
    if (!readReg16(sensorAddr, REG_AMBIENT_TEMP, &raw)) return false;

    // Bits 15-13: limit flags, bit 12: sign, bits 11-0: temp in 1/16 C (two's complement)
    float t = (raw & 0x0FFF) / 16.0f;
    if (raw & 0x1000) t -= 256.0f;
    *outC = t;
    return true;
}

bool tempAlertActive() {
    return digitalRead(PIN_IN_TEMP_SENSE_ALERT) == LOW;
}
