# Ten-Reboot Touch Validation

## Objective

Confirm that the calibrated corner-validation firmware initializes repeatedly
and that the unit-specific mapping remains valid after resets.

## Method

The reference board was reset and the standalone
`tests/touch/calibrated_corner_test` workflow was repeated ten times. Each cycle
required:

- a normal ESP32/ESP-IDF boot;
- mapping self-check success;
- display, LVGL, and touch initialization;
- four corners inside the +/-15-pixel acceptance window;
- no crash, watchdog reset, or unexpected behavior.

## Result

**Pass: 10/10 cycles.** Boot completed normally on every cycle, the calibration
remained valid, and no crashes, watchdog resets, or unexpected behavior were
observed.

## Claim limits

- This campaign validates repeated initialization of the standalone calibrated
  test, not production calibration activation.
- Ten operator-driven resets are a checkpoint-level resilience test, not a
  statistical reliability or power-cycle qualification campaign.
- Brownout, interrupted flash, temperature variation, and long-duration touch
  use were not part of the campaign.
