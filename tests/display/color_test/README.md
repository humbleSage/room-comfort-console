# ILI9341 Full-Screen Color Validation

## Purpose

This is an operator-assisted hardware validation tool.

The firmware verifies:
- initialization
- transfer completion
- display addressing
- expected color sequence

The operator verifies:
- actual color appearance
- coverage
- visible defects
- orientation

This standalone ESP-IDF application validates the Room Comfort Console display
path without starting LVGL or touch input. It displays:

1. Red
2. Green
3. Blue
4. Black
5. White

Each completed full-screen color remains visible for 10 seconds. The test runs
once and leaves white displayed. Reset the board to repeat it.

## Build and run

From the repository root:

```bash
idf.py -C tests/display/color_test build
idf.py -C tests/display/color_test -p /dev/ttyUSB0 flash monitor
```

The normal Room Comfort Console firmware is a separate ESP-IDF project and is
not changed or started by this validation application.

## Evidence checklist

For every color, capture a photograph that includes the complete illuminated
panel, all four edges and corners, and enough of the board to establish its
orientation. Record:

- Test date and operator
- Board revision or identifier
- Firmware version/commit shown in the serial log
- Expected and observed color
- Whether red and blue appear in the correct order
- Whether every edge, corner, row, and column is filled
- Any stale pixels, clipping, tearing, flicker, gradients, or stuck pixels
- The corresponding serial output

A successful transfer reported by firmware confirms only the software and SPI
operation. Color accuracy, coverage, and panel quality require visual review.
