#pragma once

#include "driver/gpio.h"
#include "driver/spi_master.h"

#define CYD_LCD_HOST        SPI2_HOST
#define CYD_PIN_LCD_MOSI    GPIO_NUM_13
#define CYD_PIN_LCD_CLK     GPIO_NUM_14
#define CYD_PIN_LCD_CS      GPIO_NUM_15
#define CYD_PIN_LCD_DC      GPIO_NUM_2
#define CYD_PIN_TOUCH_CS    GPIO_NUM_33
#define CYD_PIN_BME_SDA     /* TBD */
#define CYD_PIN_BME_SCL     /* TBD */