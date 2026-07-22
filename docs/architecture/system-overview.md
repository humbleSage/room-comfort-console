# System Overview

## Purpose and scope

The Room Comfort Console is intended to sense room conditions, present them
locally, accept touch commands, retain settings, and optionally integrate with
local automation services. Phase 0--2 deliberately establishes only the
platform needed for later application work.

The completed baseline includes:

- a verified reference board and hardware map;
- an ESP-IDF project with pinned dependencies;
- a board-support package for display, touch, LVGL, and backlight;
- standalone display and touch validation applications;
- a fixed portrait reference configuration.

Environmental sensing, application state, persistence, Wi-Fi, MQTT, and Home
Assistant integration are later phases.

## Software decomposition

```text
Future application components
        |
        | stable value-oriented operations
        v
components/bsp_cyd
        |
        +-- display ownership
        |     +-- ESP-IDF SPI master
        |     +-- esp_lcd panel I/O
        |     `-- ILI9341 panel driver
        |
        +-- touch ownership
        |     +-- ESP-IDF SPI master
        |     +-- esp_lcd_touch
        |     `-- XPT2046 driver
        |
        +-- graphics integration
        |     +-- ESP LVGL Port
        |     `-- LVGL 9
        |
        `-- backlight ownership
              `-- GPIO21, binary off/on
```

The BSP is the boundary between product/application behavior and physical
board knowledge. It is not merely a pin table: it owns initialization order,
resource lifetime, display and touch handles, transfer buffers, coordinate
policy, and the synchronization required by LVGL.

## Initialization sequence

The normal reference application requests a display configuration and calls
the BSP. The BSP then:

1. initializes the backlight in the off state;
2. initializes SPI2 and the ILI9341 panel;
3. initializes ESP LVGL Port and registers the display;
4. initializes SPI3 and the XPT2046 controller;
5. registers touch as an LVGL pointer device;
6. exposes BSP locking for application-side LVGL operations.

Initialization failures unwind completed display, LVGL, and touch stages. The
standalone validation applications use narrow validation lifecycles so that
test code still does not own hardware details.

## Stable boundary

Application code may depend on:

- BSP initialization succeeding or returning an ESP-IDF error;
- value-oriented display configuration;
- backlight off/on requests through the brightness operation;
- BSP-provided LVGL locking;
- future application-facing services added deliberately to the BSP contract.

Application code must not depend on:

- GPIO numbers or active levels;
- SPI host numbers, bus initialization, or chip-select behavior;
- ILI9341 or XPT2046 handles and controller commands;
- DMA buffer allocation or display-transfer callbacks;
- how a future PWM implementation maps a requested brightness value;
- unit-specific raw calibration constants.

This separation makes the architecture reusable: a different board can
provide the same logical services while replacing its physical implementation.
