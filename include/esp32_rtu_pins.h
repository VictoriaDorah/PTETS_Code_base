#ifndef BOARD_PINS_HEADER
#define BOARD_PINS_HEADER

#ifdef CONVERT_GPIO_TO_ESPGPIO
#define GPIO(num) GPIO_NUM_##num
#else
#define GPIO(num) num
#endif

// ============================
// PWM Signals
// ============================
#define PIN_OUT_PWM0 GPIO(26)
#define PIN_OUT_PWM1 GPIO(25)
#define PIN_OUT_PWM2 GPIO(33)
#define PIN_OUT_PWM3 GPIO(32)
#define PIN_OUT_PWM4 GPIO(2)
#define PIN_OUT_PWM5 GPIO(17)
#define PIN_OUT_PWM6 GPIO(13)
#define PIN_OUT_PWM7 GPIO(14)

// ============================
// Load Relay Control
// ============================
#define PIN_OUT_LOAD_SW GPIO(27)

// ============================
// UI Controls
// ============================
#define PIN_IN_UI_POT0 GPIO(36)
#define PIN_IN_UI_POT1 GPIO(39)
#define PIN_IN_UI_POT2 GPIO(34)
#define PIN_IN_UI_POT3 GPIO(35)

#define PIN_IN_UI_BTN0 GPIO(15)
#define PIN_IN_UI_BTN1 GPIO(16)

// ============================
// I2C (LCD and TEMP Sense)
// ============================
#define PIN_I2C_SDA GPIO(22) // swap with SCL = 22
#define PIN_I2C_SCL GPIO(21) // 21

#define I2C_ADDR_TEMPSENSE 0x18 //Standard 7-bit I^2C adress
#define I2C_ADDR_LCD 0x27 //Standard 7-bit I^2C adress

#define PIN_IN_TEMP_SENSE_ALERT GPIO(4)


// ============================
// ADC 1 & 2 SPI
// ============================
#define PIN_SPI_SCLK GPIO(18)
#define PIN_SPI_MOSI GPIO(17)

#define PIN_SPI_ADC1_CS_N GPIO(5)
#define PIN_SPI_ADC2_CS_N GPIO(0)

#define PIN_SPI_ADC1_MISO GPIO(5)
#define PIN_SPI_ADC1_RDY GPIO(5)

#define PIN_SPI_ADC2_MISO GPIO(12)
#define PIN_SPI_ADC2_RDY GPIO(12)

#endif // BOARD_PINS_HEADER
