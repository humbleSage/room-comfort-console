# Reference Board

## Identity

The Phase 0--2 reference build uses one ShenZhen QDtech E32R28T board.

| Item | Verified value |
|---|---|
| MCU module | ESP32-WROOM-32E |
| Flash | 4 MB |
| Display | ILI9341V, 240 x 320 |
| Touch | XPT2046 resistive controller |
| Programming interface | USB-C through the onboard USB-to-serial interface |
| Reference orientation | Portrait |

“Cheap Yellow Display” describes a family of boards rather than a reliable
schematic identity. The manufacturer/model and physical board in hand are the
reference for this BSP.

## BSP-owned interfaces

| Peripheral | ESP32 resource | Signals |
|---|---|---|
| ILI9341 LCD | SPI2 | SCLK GPIO14, MOSI GPIO13, MISO GPIO12, CS GPIO15, DC GPIO2 |
| LCD reset | Board EN net | Shared with ESP32 reset; no application GPIO |
| Backlight | GPIO output | GPIO21, active high |
| XPT2046 touch | SPI3 | SCLK GPIO25, MOSI GPIO32, MISO GPIO39, CS GPIO33 |
| Touch interrupt | Reserved input | GPIO36; Phase 2 uses polling |

The LCD and touch devices use different physical clock/data signal groups. The
BSP assigns SPI2 to the display and SPI3 to touch, so no cross-device shared-bus
arbitration is required for those two devices.

## Other board resources

| Peripheral | Signals | Phase 0--2 status |
|---|---|---|
| microSD | SCLK GPIO18, MOSI GPIO23, MISO GPIO19, CS GPIO5 | Documented, not implemented |
| SPI expansion | Shares GPIO18/19/23, CS GPIO27 | Documented, not implemented |
| RGB LED | GPIO22/16/17, active low | Not used by reference application |
| Battery monitor | GPIO34 ADC input | Not used |
| Audio | Enable GPIO4, DAC GPIO26 | Not used |
| UART0 | RX GPIO3, TX GPIO1 | Programming and logging |

Although the microSD socket is a third physical SPI signal group, classic ESP32
provides only the two general-purpose hardware SPI hosts allocated to display
and touch in the current BSP. Supporting microSD concurrently would require a
revised resource strategy.

## Verified constraints

- GPIO34, GPIO35, GPIO36, and GPIO39 are input-only.
- GPIO0 is a boot-strapping pin.
- GPIO1 and GPIO3 are used by UART0 during programming and logging.
- GPIO6 through GPIO11 are reserved for module flash.
- The LCD reset input is tied to EN.
- No BME280 wiring or dedicated I2C allocation is part of Phase 0--2.

The original `docs/board-revision.md` inventory is retained as historical board
documentation. This page is the canonical Phase 0--2 hardware summary.
