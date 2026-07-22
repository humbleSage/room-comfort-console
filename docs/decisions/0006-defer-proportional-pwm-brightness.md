# ADR 0006: Defer Proportional PWM Brightness

- Status: Deferred enhancement
- Scope: Phase 2 backlight behavior

## Context

The BSP exposes a percentage-shaped brightness operation, but the implemented
hardware path configures GPIO21 as a digital output. A request of `0` turns the
backlight off; any value from `1` through `100` turns it fully on. A proposed
10--100 percent sweep would therefore display identical electrical behavior at
every nonzero step.

## Decision

Retain and document binary off/on behavior for Phase 2. Do not add a
validation-only PWM mode or change production backlight behavior as part of the
completion checkpoint.

## Consequences

- Phase 2 makes an accurate, bounded claim instead of producing misleading
  percentage-sweep evidence.
- Backlight GPIO ownership remains inside the BSP.
- Callers must not assume that nonzero percentages are proportional.
- Dimming and automatic brightness are unavailable.

## Future impact

Intentional scope limitation. Current hardware interface provides binary
backlight behavior. Proportional PWM brightness remains a future BSP
enhancement. It should preserve application-facing ownership while defining
frequency, resolution, mapping, concurrency, cleanup, and validation policy.
