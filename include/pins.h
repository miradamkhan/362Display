#ifndef PINS_H
#define PINS_H

// TFT (ILI9341 / MSP2202)
#define TFT_SPI_PORT spi1
#define TFT_PIN_SCK 14
#define TFT_PIN_MOSI 15
#define TFT_PIN_CS 13
#define TFT_PIN_DC 12
#define TFT_PIN_RST 11
// Optional TFT backlight pin if you wire LED control separately.
// Set to -1 when backlight is tied to 3.3V externally.
#define TFT_PIN_BL (-1)

// I2C EEPROM (24AA32AF)
#define EEPROM_I2C_PORT i2c0
#define EEPROM_PIN_SDA 4
#define EEPROM_PIN_SCL 5
#define EEPROM_ADDR 0x50

// Joystick
#define JOYSTICK_PIN_X 45
#define JOYSTICK_PIN_Y 44
#define JOYSTICK_PIN_BTN 6

// Audio
#define AUDIO_PWM_PIN 30

// Debug LED
#define DEBUG_LED_PIN 17

// Free GPIO
#define FREE_PIN_1 7
#define FREE_PIN_2 8
#define FREE_PIN_3 9
#define FREE_PIN_4 10
#define FREE_PIN_5 18
#define FREE_PIN_6 19

#endif // PINS_H
