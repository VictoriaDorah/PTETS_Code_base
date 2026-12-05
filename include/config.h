
#ifndef CONFIG_H
#define CONFIG_H

// Heater configuration
#define NUM_HEATERS 8
#define NUM_PHASES 4
#define HEATERS_PER_PHASE 2

// TDP configuration (Table II.I-1)
#define MIN_TDP_WATTS 0
#define MAX_TDP_WATTS 320

// PWM configuration
#define PWM_FREQUENCY 1000      // Hz; heaters are thermally slow, 1 kHz is plenty
#define PWM_RESOLUTION 10       // bits -> 1024 counts per period
#define PWM_STEP_PERCENT 25
#define PWM_NUM_STEPS (100 / PWM_STEP_PERCENT)   // 4 intervals -> 0/25/50/75/100%

// Load relay configuration
// 1 = relay wired NC (current PCB rev): coil energized = load DISCONNECTED,
//     so drive LOW to connect heaters, HIGH to disconnect.
//     WARNING: fails unsafe - if the ESP32 is off/booting/crashed the relay
//     drops to NC and heaters are connected; only the MOSFET gate pulldowns
//     keep them off. Bodge to NO before unattended use.
// 0 = relay wired NO (intended): HIGH connects heaters.
#define RELAY_ACTIVE_LOW 1

// Ambient temperature sensor (MCP9808 on I2C)
#define I2C_CLOCK_HZ 100000
#define TEMP_READ_PERIOD_MS 500   // sensor converts every ~250 ms at 0.0625 C
#define TEMP_RETRY_PERIOD_MS 5000 // re-probe the sensor this often if it's missing
#define TEMP_MAX_READ_FAILS 3     // consecutive failed reads before re-probing
#define TEMP_DEBUG 1              // 1 = log every address/register check, 0 = summary only

// ADC configuration
#define ADC_RESOLUTION_BITS 12
#define ADC_MAX_VALUE 4095
#define ADC_SAMPLES 16          // averaged per read
#define ADC_HYSTERESIS 64       // counts; stops flicker at step boundaries

#endif
