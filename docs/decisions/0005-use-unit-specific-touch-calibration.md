# ADR 0005: Use Unit-Specific Touch Calibration

- Status: Accepted for validation; production activation deferred
- Scope: Tested physical reference unit in portrait orientation

## Context

Raw XPT2046 coordinates vary with the resistive panel and controller. Generic
constants would make an unsupported accuracy claim. Four repeatable inset
measurements showed reversed raw X, normal raw Y, and enough stability to derive
a linear mapping for the tested unit.

## Decision

Derive calibration endpoints from measured corner data and validate the mapping
in a standalone calibrated-corner test. Use integer arithmetic, deterministic
nearest rounding, and clamping to the 240 x 320 logical area.

## Consequences

- The four documented targets passed within a +/-15-pixel acceptance window.
- The mapping is reproducible and controller details remain behind the BSP.
- The constants apply only to the measured unit and orientation.
- The validation does not prove every point on the touch surface.
- The calibration is not persisted or activated in the normal production touch
  path at the Phase 2 checkpoint.

## Future impact

Production activation should define a board identity, storage schema, validity
checks, fallback policy, recalibration workflow, and per-orientation behavior.
