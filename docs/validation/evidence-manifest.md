# Phase 0--2 Evidence Manifest

## Baseline

| Field | Value |
|---|---|
| Repository tag | `phase-2` |
| Source commit | `0de1778504b911e159d96d9e4588edb10757f20a` |
| Validation date | 2026-07-21 completion checkpoint |
| Board family | ShenZhen QDtech E32R28T |
| MCU | ESP32-WROOM-32E |
| ESP-IDF | 5.5.4 |
| LVGL | 9.5.0 |
| ESP LVGL Port | 2.8.0~1 |
| Logical geometry | Portrait, 240 x 320 |

## Manifest

| ID | Claim | Repository artifact | Result record | Raw evidence location |
|---|---|---|---|---|
| P1-BOOT | Clean build, flash, and boot baseline | Root ESP-IDF project | Phase 0--2 report | Separate historical archive |
| P1-RESET | Ten consecutive baseline boots | Root ESP-IDF project | Phase 0--2 report | Separate historical archive |
| P2-DISPLAY | ILI9341 color order and coverage | `tests/display/color_test` | [Display validation](display-validation.md) | Separate historical archive |
| P2-LVGL | LVGL display registration and UI rendering | Normal BSP initialization | [Display validation](display-validation.md#lvgl-integration) | Separate historical archive |
| P2-RAW | Raw XPT2046 four-corner acquisition | `tests/touch/raw_corner_test` | [Raw touch](raw-touch-validation.md) | Separate historical archive |
| P2-CAL | Unit-specific mapping at four targets | `tests/touch/calibrated_corner_test` | [Calibrated touch](calibrated-touch-validation.md) | Separate historical archive |
| P2-REBOOT | Calibration remains valid through ten resets | Calibrated corner test | [Reboot validation](reboot-validation.md) | Separate historical archive |
| P2-BL | Backlight implementation is binary | `bsp_cyd_backlight.c` | Deferred-enhancement record | Source implementation and historical analysis |

## Evidence limits

- The physical board does not yet have a repository-stable unit identifier.
- Calibration evidence applies only to the measured unit.
- Four-corner results do not prove accuracy over every point on the panel.
- The reboot campaign exercised the calibrated validation firmware, not a
  production application with calibrated mapping enabled.
- Brightness was evaluated by implementation inspection and behavior; no
  proportional sweep is claimed.
- Original media and complete serial output remain outside this repository by
  design.
