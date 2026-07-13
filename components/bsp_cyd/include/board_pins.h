#pragma once

#include "driver/gpio.h"
#include "driver/spi_master.h"

/*
 *  QDtech E32R28T CYD Board Pin Definitions
 *
 *  Display:
 *      Controller: ILI9341
 *      Bus:        SPI2_HOST
 *  Touch:
 *      Controller: XPT2046
 *      Bus:        SPI2_HOST (shared)
 *
 *  LCD and touch controller share the SPI2 bus.
 *  Device ownership is controlled through separate chip-select pins:
 *
 *  LCD:
 *      CS = GPIO_NUM_15
 *
 *  Touch:
 *      CS = GPIO_NUM_33
 *
 *  Only one SPI device should communicate at a time.
 *
 */


#define CYD_LCD_HOST        SPI2_HOST

// LCD Pins
#define CYD_PIN_LCD_MOSI    GPIO_NUM_13
#define CYD_PIN_LCD_MISO    GPIO_NUM_12
#define CYD_PIN_LCD_CLK     GPIO_NUM_14
#define CYD_PIN_LCD_CS      GPIO_NUM_15
#define CYD_PIN_LCD_DC      GPIO_NUM_2
#define CYD_PIN_LCD_RESET   (-1)            // LCD reset tied to ESP32 EN. No GPIO control.

// Backlight
#define CYD_PIN_LCD_BL      GPIO_NUM_21

// Touch Pins
#define CYD_PIN_TOUCH_MOSI  GPIO_NUM_32
#define CYD_PIN_TOUCH_MISO  GPIO_NUM_39
#define CYD_PIN_TOUCH_CLK   GPIO_NUM_25
#define CYD_PIN_TOUCH_CS    GPIO_NUM_33
#define CYD_PIN_TOUCH_IRQ   GPIO_NUM_36

// Future Sensors
#define CYD_PIN_BME_SDA     /* TBD */
#define CYD_PIN_BME_SCL     /* TBD */