# Room Comfort Console

Room Comfort Console is an ESP32-based environmental console project built to
develop a dependable embedded platform before adding sensing, application
state, persistence, or network services. The completed Phase 0--2 baseline
establishes the reference hardware, a board-support package (BSP), display and
LVGL integration, touch acquisition, and repeatable hardware-in-loop
validation.

## Project status

**Phases 0--2 complete.** The archived implementation baseline is tagged
`phase-2` at commit `0de1778`.

| Item | Reference configuration |
|---|---|
| Board | ShenZhen QDtech E32R28T |
| MCU | ESP32-WROOM-32E |
| Display | ILI9341V, 240 x 320, RGB565 |
| Touch | XPT2046 resistive controller |
| Framework | ESP-IDF 5.5.4 |
| Graphics | LVGL 9.5.0 with ESP LVGL Port 2.8.0~1 |
| Reference orientation | Portrait, 240 x 320 |

## Current capabilities

- Board-specific GPIO, SPI, display, touch, backlight, and LVGL integration
  are contained in `components/bsp_cyd`.
- The ILI9341 display initializes through `esp_lcd` and renders LVGL content.
- The XPT2046 controller is acquired through the BSP and can be registered as
  an LVGL pointer device.
- Standalone validation applications exercise full-screen color output, raw
  four-corner touch acquisition, and unit-specific calibrated mapping.
- The backlight supports deterministic off/on behavior through the BSP.

## Validation status

The project uses operator-assisted hardware-in-loop validation. These tests
exercise physical hardware and are not replacements for conventional automated
unit tests.

| Area | Status | Evidence |
|---|---|---|
| Display | Pass | [Full-screen color validation](docs/validation/display-validation.md) |
| LVGL | Pass | [UI rendering and integration](docs/validation/display-validation.md#lvgl-integration) |
| Raw touch | Pass | [Four-corner raw validation](docs/validation/raw-touch-validation.md) |
| Calibration | Pass | [Unit-specific calibrated validation](docs/validation/calibrated-touch-validation.md) |
| Reboot resilience | Pass | [Ten-reboot validation](docs/validation/reboot-validation.md) |
| Brightness | Deferred | Binary backlight behavior confirmed; proportional PWM is not implemented |

The calibrated validation proves the mapping for the tested physical unit. The
unit-specific calibration is not activated in the normal production touch path
at this checkpoint.

## Architecture

```text
Application
    |
    v
bsp_cyd public interface
    |
    +-- display ----> esp_lcd ----> ILI9341V
    +-- touch ------> esp_lcd_touch / XPT2046
    +-- LVGL -------> esp_lvgl_port
    +-- backlight --> GPIO21, binary off/on
```

Application code does not own or depend on raw GPIO assignments, SPI host
setup, controller handles, display transfer buffers, or a future PWM
implementation. See the [architecture overview](docs/architecture/system-overview.md)
and [BSP ownership model](docs/architecture/bsp-boundary-and-ownership.md).

## Known limitations

- The reference build is intentionally locked to portrait orientation.
- Touch calibration values are specific to the measured physical unit.
- Unit-specific calibrated mapping is validated but not enabled in the normal
  production touch path.
- Backlight control is binary: `0%` is off and any nonzero request is on.
- Generalized display/touch rotation and proportional PWM brightness remain
  future BSP enhancements, not incomplete Phase 2 work.
- The current SPI host allocation leaves no persistent hardware SPI host for
  the separate microSD/expansion signal group.

## Build, flash, and monitor

Activate an ESP-IDF 5.5.4 environment, then run from the repository root:

```bash
idf.py build
idf.py -p /dev/ttyUSB0 flash monitor
```

Replace `/dev/ttyUSB0` with the serial port for the connected board. Each
standalone validation application has its own build and operator instructions
under `tests/`.

## Repository layout

```text
components/bsp_cyd/    Reference-board BSP
components/            Pinned display and LVGL integration components
main/                  Reference application composition
tests/display/         Standalone display validation
tests/touch/           Standalone raw and calibrated touch validation
docs/                  Engineering documentation and Phase 0--2 record
```

Start with the [documentation index](docs/README.md) or read the
[Phase 0--2 completion report](docs/phase-reports/phase-0-2-completion.md).

## Roadmap

- Phase 3: UI against simulated application state
- Phase 4: BME280 integration and single-writer application core
- Later phases: commands, persistent settings, optional networking, MQTT, and
  Home Assistant integration

Deferred BSP work is tracked separately in
[Deferred BSP Enhancements](docs/future/deferred-bsp-enhancements.md).

## AI-assisted development disclosure

AI tools were used during this project as a coach, pair programmer, and
documentation librarian. They helped explore technical questions, review
implementation approaches, organize evidence, and draft or refine portions of
the code and documentation.

The project owner selected the reference sources, defined the requirements and
scope, made the engineering and architectural decisions, performed the physical
hardware validation, and reviewed the resulting work. Responsibility for the
project and its published claims remains with the project owner.

## License

This repository is currently maintained as a personal learning project. No
repository-level license file has been provided.
