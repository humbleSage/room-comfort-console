# ADR 0002: Establish the BSP Hardware Boundary

- Status: Accepted
- Scope: Board-specific hardware integration

## Context

The selected board was capable, but it did not provide a complete, verified BSP
experience for the chosen ESP-IDF and LVGL stack. Direct hardware knowledge in
`main` would couple product behavior to GPIO assignments, controller drivers,
and resource lifetimes.

## Decision

Place board-specific initialization, GPIO, SPI, display, touch, backlight,
LVGL registration, and validation-facing operations in `components/bsp_cyd`.
Expose value-oriented operations rather than hardware handles.

## Consequences

- Application code remains independent of the physical pin map.
- One subsystem owns initialization and cleanup for each hardware resource.
- Standalone tests reuse the same hardware implementation as production.
- BSP interfaces require care because they become architectural contracts.

## Future impact

Rotation, persistent calibration, PWM brightness, or a different board driver
should be absorbed by the BSP where possible. Application changes should be
required only when the logical product capability changes.
