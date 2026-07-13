#pragma once

#include "driver/gpio.h"
#include "driver/spi_master.h"

/*
 * ShenZhen QDtech E32R28T board hardware map
 *
 * Sources:
 *   - E32R28T & E32N28T Specification V1.0
 *   - E32R28T & E32N28T ESP32-32E Demo Instructions
 *   - Manufacturer schematic for the 2.8-inch ESP32-32E display module
 *
 * SPI topology
 * ------------
 * The ILI9341 LCD and XPT2046 touch controller are wired to different clock
 * and data pins. They are separate physical SPI buses, not devices on a shared
 * bus. The BSP allocation is therefore:
 *
 *   SPI2_HOST -> ILI9341: SCLK 14, MOSI 13, MISO 12, CS 15
 *   SPI3_HOST -> XPT2046: SCLK 25, MOSI 32, MISO 39, CS 33
 *
 * The microSD socket and SPI expansion connector form a third physical SPI
 * signal group on GPIO18/19/23. Because SPI2 and SPI3 are allocated above,
 * that group has no persistent hardware SPI host available in the current BSP
 * model. microSD is documented here but is not implemented by this project.
 *
 * GPIO restrictions and reserved resources
 * ----------------------------------------
 *   - GPIO34, GPIO35, GPIO36, and GPIO39 are input-only on ESP32.
 *   - GPIO0 is a boot-strapping pin and is connected to the BOOT button.
 *   - GPIO1 and GPIO3 are UART0 TX/RX and are used for programming/logging when
 *     the serial interface is active.
 *   - GPIO6 through GPIO11 are reserved for the ESP32-WROOM-32E module flash
 *     and are not available as board application GPIOs.
 *   - EN is the board reset net and is also connected to the LCD reset input;
 *     EN is not an application-controlled GPIO.
 *   - No BME sensor or dedicated I2C pin assignment is documented.
 */

/* SPI host allocation. CYD_LCD_HOST is currently logged only; neither host is initialized yet. */
#define CYD_LCD_HOST            SPI2_HOST  /* Physical bus for onboard ILI9341 LCD; referenced by current BSP stub only. */
#define CYD_TOUCH_HOST          SPI3_HOST  /* Physical bus for onboard XPT2046 touch; documented only, currently unused. */

/* ILI9341 LCD: onboard 2.8-inch 240x320 TFT; no LCD GPIO is currently driven by this project. */
#define CYD_PIN_LCD_SCLK        GPIO_NUM_14 /* SPI clock from ESP32 to onboard ILI9341; currently unused. */
#define CYD_PIN_LCD_MOSI        GPIO_NUM_13 /* SPI data from ESP32 to onboard ILI9341; currently unused. */
#define CYD_PIN_LCD_MISO        GPIO_NUM_12 /* SPI data from onboard ILI9341 to ESP32; currently unused. */
#define CYD_PIN_LCD_CS          GPIO_NUM_15 /* Active-low chip select for onboard ILI9341; currently unused. */
#define CYD_PIN_LCD_DC          GPIO_NUM_2  /* ILI9341 command/data select (RS); currently unused. */
#define CYD_PIN_LCD_RESET       (-1)        /* ILI9341 reset is tied to board EN, not a GPIO; currently unmanaged. */

/* LCD backlight: onboard white LED backlight; currently not controlled by this project. */
#define CYD_PIN_LCD_BACKLIGHT   GPIO_NUM_21 /* Active-high LCD backlight control; currently unused. */

/* XPT2046 resistive touch controller: separate physical SPI bus; currently unused by this project. */
#define CYD_PIN_TOUCH_SCLK      GPIO_NUM_25 /* SPI clock from ESP32 to onboard XPT2046; currently unused. */
#define CYD_PIN_TOUCH_MOSI      GPIO_NUM_32 /* XPT2046 DIN, SPI data from ESP32; currently unused. */
#define CYD_PIN_TOUCH_MISO      GPIO_NUM_39 /* XPT2046 DOUT, input-only ESP32 pin; currently unused. */
#define CYD_PIN_TOUCH_CS        GPIO_NUM_33 /* Active-low chip select for onboard XPT2046; currently unused. */
#define CYD_PIN_TOUCH_IRQ       GPIO_NUM_36 /* Active-low XPT2046 PENIRQ, input-only ESP32 pin; currently unused. */

/* microSD socket: separate physical SPI signal group; documented for future work and currently unused. */
#define CYD_PIN_SDCARD_SCLK     GPIO_NUM_18 /* SPI clock to onboard microSD socket; currently unused. */
#define CYD_PIN_SDCARD_MOSI     GPIO_NUM_23 /* SPI data from ESP32 to onboard microSD socket; currently unused. */
#define CYD_PIN_SDCARD_MISO     GPIO_NUM_19 /* SPI data from onboard microSD socket to ESP32; currently unused. */
#define CYD_PIN_SDCARD_CS       GPIO_NUM_5  /* Active-low chip select for onboard microSD socket; currently unused. */

/*
 * SPI expansion connector: shares SCLK/MOSI/MISO traces with the microSD
 * socket and has its own active-low CS. No external device is currently used.
 */
#define CYD_PIN_EXP_SPI_SCLK    GPIO_NUM_18 /* Expansion SPI clock, physically shared with microSD SCLK; currently unused. */
#define CYD_PIN_EXP_SPI_MOSI    GPIO_NUM_23 /* Expansion SPI output, physically shared with microSD MOSI; currently unused. */
#define CYD_PIN_EXP_SPI_MISO    GPIO_NUM_19 /* Expansion SPI input, physically shared with microSD MISO; currently unused. */
#define CYD_PIN_EXP_SPI_CS      GPIO_NUM_27 /* Active-low chip select on SPI expansion connector; currently unused. */

/* General-purpose expansion connector: also exposes 3.3 V and GND; currently unused. */
#define CYD_PIN_EXP_GPIO_INPUT  GPIO_NUM_35 /* Externally exposed input-only GPIO35; currently unused. */

/* UART connector: also exposes 5 V and GND; UART0 remains used by the development console. */
#define CYD_PIN_UART0_RX        GPIO_NUM_3  /* UART0 receive on external serial connector; used by programming/console. */
#define CYD_PIN_UART0_TX        GPIO_NUM_1  /* UART0 transmit on external serial connector; used by programming/console. */

/* Onboard common-anode RGB status LED; all channels are active-low and currently unused by this project. */
#define CYD_PIN_LED_RED         GPIO_NUM_22 /* Active-low red channel of onboard RGB LED; currently unused. */
#define CYD_PIN_LED_GREEN       GPIO_NUM_16 /* Active-low green channel of onboard RGB LED; currently unused. */
#define CYD_PIN_LED_BLUE        GPIO_NUM_17 /* Active-low blue channel of onboard RGB LED; currently unused. */

/* Battery monitoring and audio resources; currently unused by this project. */
#define CYD_PIN_BATTERY_ADC     GPIO_NUM_34 /* Input-only ADC measurement from onboard battery divider; currently unused. */
#define CYD_PIN_AUDIO_ENABLE    GPIO_NUM_4  /* Active-low enable for onboard audio amplifier; currently unused. */
#define CYD_PIN_AUDIO_DAC       GPIO_NUM_26 /* ESP32 DAC output routed through amplifier to speaker connector; currently unused. */

/* Board controls. */
#define CYD_PIN_BOOT_BUTTON     GPIO_NUM_0  /* Active-low BOOT button and ESP32 boot strap; not used by application code. */

/*
 * Known connectors without application GPIO definitions:
 *   - RESET button drives EN and also resets the ILI9341.
 *   - USB-C provides power, programming, and serial connectivity through CH340C.
 *   - Battery connector accepts a 3.7 V lithium-polymer battery.
 *   - Speaker connector carries amplified audio derived from GPIO26; it does
 *     not expose GPIO26 as a raw digital pin.
 *   - Power and ground pins on expansion connectors are not GPIO resources.
 */
