# Portrait Calibrated Four-Corner Touch Validation

## Purpose

This standalone ESP-IDF firmware validates a candidate portrait touch
calibration on the specific Room Comfort Console board from which it was
derived. It reads driver-filtered and driver-averaged 12-bit XPT2046 ADC values
through the BSP, maps them with a pure BSP value helper, and compares the
resulting logical coordinates with four displayed target centers.

This calibration is **not universal to CYD boards**. It is not persisted to
NVS and is not activated in the production touch path. Landscape and rotation
calibration are outside this test.

## Build and run

From the repository root:

```bash
idf.py -C tests/touch/calibrated_corner_test build
idf.py -C tests/touch/calibrated_corner_test -p /dev/ttyUSB0 flash monitor
```

Mapping self-checks run before display or touch hardware is initialized. Any
self-check failure aborts the firmware before hardware initialization.

## Calibration candidate and derivation

The unit-specific constants are:

```text
raw X at logical left:    3886
raw X at logical right:    159
raw Y at logical top:       87
raw Y at logical bottom:  3763
logical size:           240 x 320
```

They were derived from repeatable raw measurements at target centers inset 18
logical pixels from each edge. The two corner averages on each edge were
combined, then the measured axes were linearly extrapolated over the small
remaining distance to estimated logical edge endpoints. Raw X is reversed;
raw Y follows logical Y.

Runtime mapping uses signed 64-bit integer intermediates and deterministic
nearest-integer rounding. Values beyond calibrated raw endpoints clamp to
logical X `0..239` and Y `0..319`. No floating-point mapping is used.

## Operator procedure

Hold the tested board in portrait orientation. Leave the screen untouched for
the initial two-second no-contact observation. Then press the small white center
marker and hold steadily for roughly 1.2 seconds at each target:

1. Top-left `(18,18)`
2. Top-right `(222,18)`
3. Bottom-left `(18,302)`
4. Bottom-right `(222,302)`

Each target is 30 x 30 pixels with a 3-pixel visible screen-edge margin. Three
valid polls qualify contact, 25 samples are collected at 40 ms intervals, and
three no-contact polls qualify release. Short presses are rejected and samples
from separate presses are never combined.

Each raw sample is mapped before comparison. Raw values are never compared
directly with target coordinates.

## Acceptance and retry policy

An attempt passes when both average-coordinate conditions hold:

```text
absolute X error <= 15 pixels
absolute Y error <= 15 pixels
```

This rectangular tolerance matches the nominal center-to-edge distance of the
30-pixel target and is appropriate for fingertip use on a resistive panel. No
radial or hard spread threshold is used. Raw and mapped ranges are logged for
later stability review.

An out-of-tolerance complete attempt logs all statistics, displays `RETRY`,
requires stable release, clears that attempt, and repeats the same corner. A
passing attempt displays `PASS` and advances only after stable release.

## Evidence to capture

Record:

- test date, operator, physical board identifier, and board revision;
- firmware version, build metadata, ESP-IDF version, and reset reason;
- mapping self-check output;
- calibration constants, policy, clamp policy, targets, and tolerance;
- initial no-contact results and any read errors;
- raw and mapped min/max/average/range for every complete attempt;
- expected coordinates, signed and absolute errors, PASS/RETRY decisions;
- rejected and out-of-tolerance attempt counts;
- photographs of the four target interactions and completion screen.

After four passing corners, the final screen and validation resources remain
initialized. Reset the board to repeat the test.

Passing this artifact validates the documented four corners on this physical
unit. It does not yet prove accuracy at the center or across the complete touch
surface. No calibration is saved or enabled in production by this firmware.
