# Validation

## Philosophy

Room Comfort Console uses small, independently buildable validation firmware to
prove specific hardware claims. Each application reuses the BSP rather than
copying GPIO, SPI, display, or touch initialization into test code.

The Phase 0--2 validations are hardware-in-loop tests:

- firmware verifies initialization, transfers, state transitions, timing, and
  numerical acceptance criteria;
- an operator verifies physical appearance, target interaction, and perceived
  responsiveness;
- serial output and photographs preserve the result.

These are not traditional automated unit tests. The calibrated touch firmware
does include deterministic mapping self-checks, but final display and touch
acceptance still depends on the physical reference board.

## Evidence rules

A validation claim should identify:

- the physical board or unit;
- firmware name and source commit;
- ESP-IDF and dependency versions;
- orientation and logical geometry;
- operator procedure;
- explicit pass/fail criteria;
- observed result and known claim limits.

A successful software call is not sufficient evidence of correct visible
color, physical coverage, touch placement, or perceptual responsiveness.

## Phase 0--2 validations

| Validation | Result | Procedure |
|---|---|---|
| Display colors | Pass | [`tests/display/color_test`](../../tests/display/color_test/README.md) |
| LVGL rendering | Pass | Reference BSP initialization and rendered validation screen |
| Raw four-corner touch | Pass | [`tests/touch/raw_corner_test`](../../tests/touch/raw_corner_test/README.md) |
| Calibrated four-corner touch | Pass | [`tests/touch/calibrated_corner_test`](../../tests/touch/calibrated_corner_test/README.md) |
| Ten calibrated-test reboots | Pass, 10/10 | Repeated calibrated corner validation |
| Proportional brightness | Deferred | Binary behavior confirmed; no sweep claimed |

See the [evidence manifest](evidence-manifest.md) for traceability and the
individual result pages for acceptance boundaries.

## Archive boundary

This repository contains procedures and engineering result summaries. Original
photographs, full serial captures, and the unedited development journal remain
in the separate historical archive. Their absence from Git does not expand the
claims made by these summaries.
