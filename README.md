# Room Comfort Console

An ESP32-based environmental monitoring console built as a long-term
embedded systems learning project.

The Room Comfort Console is being developed as a complete embedded device built around an ESP32 touchscreen display. The goal is to develop a reusable embedded architecture combining hardware abstraction, firmware organization,
graphical interfaces, sensing, and network integration.

## Current Status

**Phase:** Phase 2 In Progress - Display, Backlight, and Touch BSP

**Firmware Version:** 0.1.0

**Platform:**

-   ESP-IDF 5.5.4
-   ESP32-WROOM-32E
-   LVGL 9.5.x
-   esp_lvgl_port 2.x

Completed:

-   ESP-IDF project structure
-   Remote development workflow
-   BSP architecture
-   ILI9341 display integration
-   LVGL display support
-   XPT2046 touchscreen integration
-   LVGL input registration
-   Touch/display orientation handling

Planned:

-   BME280 environmental sensing
-   Application state architecture
-   FreeRTOS task design
-   Persistent settings
-   MQTT communication
-   Home Assistant integration

## Hardware

Board:

**ShenZhen QDtech E32R28T**

Features:

-   ESP32-WROOM-32E
-   ILI9341 240x320 display
-   XPT2046 resistive touch controller
-   4 MB flash
-   USB-C programming interface

Board-specific hardware details live inside:

    components/bsp_cyd/

## Architecture
```text
    Application
    |
    v
bsp_cyd public interface
    |
    +-- bsp_cyd_display
    |       |
    |       v
    |     esp_lcd
    |       |
    |       v
    |     ILI9341
    |
    +-- bsp_cyd_touch
    |       |
    |       v
    |  esp_lcd_touch
    |       |
    |       v
    |     XPT2046
    |
    +-- bsp_cyd_lvgl
            |
            v
      esp_lvgl_port
            |
            v
          LVGL
```

Hardware details remain inside the BSP. Application code does not
directly depend on GPIO assignments, SPI configuration, display
controllers, or touch calibration.

## Display and Touch Orientation

Display and touch coordinate systems are independent.

Display:

``` c
swap_xy = false
mirror_x = true
mirror_y = false
```

Touch:

``` c
swap_xy = false
mirror_x = true
mirror_y = false
```

## Development Environment

    CLion
       |
    Remote Development
       |
    core-dev
       |
    ESP-IDF 5.5.4
       |
    ESP32 Hardware

## Build / Flash / Monitor

Activate ESP-IDF:

``` bash
get_idf55
```

Build:

``` bash
idf.py build
```

Flash and monitor:

``` bash
idf.py -p /dev/ttyUSB0 flash monitor
```

## Project Structure

    room-comfort-console/

    ├── main/
    ├── components/
    │   └── bsp_cyd/
    ├── docs/
    ├── dependencies.lock
    ├── sdkconfig.defaults
    └── CMakeLists.txt

## Development Philosophy

-   Hardware-specific knowledge belongs in hardware-specific components.
-   Application logic should remain portable.
-   Local operation should not depend on network availability.
-   Each subsystem should have a clear owner.

## Roadmap

- Phase 0 — Prepare the Project Without Expanding It
- Phase 1 — Freeze the Platform and Understand the Board
- Phase 2 — Display, Backlight, and Touch BSP
- Phase 3 — UI Against Simulated State
- Phase 4 — BME280 and the Single-Writer Application Core
- Phase 5 — Commands and Persistent Settings
- Phase 6 — Wi-Fi as an Optional Service
- Phase 7 — MQTT Contract
- Phase 8 — Home Assistant Integration
- Phase 9 — Failure Testing and Reference Release

## Why This Project Exists

The goal is not just to make an ESP32 display something.

The goal is to understand how a small embedded product is designed,
structured, tested, and expanded.

Every completed phase should leave behind:

-   working hardware
-   documented decisions
-   recorded evidence
-   reusable architecture

## License

Personal learning project.
