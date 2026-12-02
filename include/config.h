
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

// ADC configuration
#define ADC_RESOLUTION_BITS 12
#define ADC_MAX_VALUE 4095
#define ADC_SAMPLES 16          // averaged per read
#define ADC_HYSTERESIS 64       // counts; stops flicker at step boundaries

#endif
