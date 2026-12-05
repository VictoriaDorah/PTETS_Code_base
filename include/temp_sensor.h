#ifndef TEMP_SENSOR_H_
#define TEMP_SENSOR_H_

// Ambient temperature sensor on I2C (MCP9808 @ I2C_ADDR_TEMPSENSE).
// Returns true if the chip answered with the expected manufacturer/device ID.
bool initializeTempSensor();

// Reads ambient temperature in deg C. Returns false on I2C failure
// (outC is left untouched).
bool readAmbientTemp(float* outC);

// I2C address the sensor was found at, or 0 if not found.
unsigned char tempSensorAddress();

// True when the sensor's ALERT output is asserted (active-low, open-drain).
// Limits are not programmed yet, so this stays idle until the thermal
// cutaway work configures them.
bool tempAlertActive();

#endif
