# ADR 0001: Select the E32R28T Reference Board

- Status: Accepted
- Scope: Phase 0 and later reference builds

## Context

“Cheap Yellow Display” identifies a broad family of inexpensive ESP32 display
boards. Pin assignments, peripherals, and revisions vary, so a generic CYD
identity was not sufficient for a reproducible BSP.

The board in hand was identified as a ShenZhen QDtech E32R28T with an
ESP32-WROOM-32E, ILI9341V display, and XPT2046 touch controller.

## Decision

Use one verified QDtech E32R28T as the physical reference for the Phase 0--2
baseline. Manufacturer documentation and observations from that unit take
precedence over generic CYD examples.

## Consequences

- Board assumptions can be explicit and testable.
- Validation results apply to the identified reference hardware, not every CYD.
- Unit-specific calibration must not be presented as universal.
- Other CYD variants require a separate hardware map or BSP adaptation.

## Future impact

The logical BSP services may be reused, but a new board port must verify its own
GPIO map, controllers, bus allocation, reset wiring, and calibration policy.
