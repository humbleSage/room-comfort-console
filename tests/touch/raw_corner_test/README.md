# XPT2046 Raw Four-Corner Touch Validation

## Purpose

This standalone, operator-assisted ESP-IDF firmware records raw touch behavior
at the four corners of the portrait Room Comfort Console display. It uses the
existing CYD BSP for all display, touch, SPI, and GPIO ownership and does not
start the production application.

Here, **raw** means driver-filtered and driver-averaged 12-bit XPT2046 ADC X/Y
coordinates before coordinate scaling, swapping, mirroring, or calibration.
Each reported sample is not an individual ADC conversion.

The measurements are evidence for later engineering work. They are **not
calibration values**, and this firmware neither derives nor applies calibration.

## Build and run

From the repository root:

```bash
idf.py -C tests/touch/raw_corner_test build
idf.py -C tests/touch/raw_corner_test -p /dev/ttyUSB0 flash monitor
```

## Operator procedure

Hold the board in portrait orientation with a logical resolution of 240 x 320.
Leave the panel untouched during the initial two-second no-contact observation.
Then follow the displayed targets in this order:

1. Top-left
2. Top-right
3. Bottom-left
4. Bottom-right

Each 30 x 30 target has its center inset 18 logical pixels from both nearest
screen edges, leaving a 3-pixel visible margin around the complete target. The
target centers are `(18, 18)`, `(222, 18)`, `(18, 302)`, and `(222, 302)`.
This near-edge geometry is intentional so the measurements capture useful
corner and edge behavior rather than only general quadrant response.

Press the small white center marker deliberately and hold for about 1.2 seconds.
The firmware requires three valid polls to qualify contact, then records 25
samples at 40 ms intervals. Release fully after each accepted target. Three
consecutive no-contact polls are required before the next target appears.

If released early, the complete attempt is rejected. The display asks the
operator to release fully and retry the same corner. Samples from separate
presses are never combined.

The displayed target positions guide repeatable physical presses only. The
firmware does not compare raw readings with these logical coordinates, use them
to judge raw values, or derive calibration from them.

## Serial results

The log includes reproducibility metadata, the raw-data definition, initial
no-contact behavior, contact and release timing under the configured polling
policy, read errors, rejected attempts, and these statistics per corner:

- sample count;
- X and Y minimum, maximum, average, and range;
- qualification, collection, and release timing;
- rejected-attempt and read-error counts.

No-contact is represented explicitly as `contact=false` and
`coordinate_valid=false`. Coordinates are never interpreted as current or
valid in that state, including after release.

Polling timestamps describe behavior under the 40 ms polling policy; they do
not alone prove suitability for UI use. Record an explicit operator assessment:

```text
Responsiveness: PASS / FAIL
Targets reacted promptly and consistently enough for intended UI use: YES / NO
Notes:
```

## Evidence checklist

Capture:

- test date, operator, board revision, and board identifier;
- firmware name/version, build date/time, ESP-IDF version, and reset reason;
- complete serial metadata and four-corner summary;
- initial untouched and post-release no-contact observations;
- photographs of each target being tested and the completion screen;
- read errors and rejected attempts;
- consistency across all four targets;
- the explicit operator responsiveness PASS/FAIL assessment.

After success, the final screen remains visible and LVGL, display, touch, SPI,
and backlight intentionally remain initialized. Reset the board to tear down and
repeat the test. Controlled cleanup is reserved for initialization failures or
aborted runs.
