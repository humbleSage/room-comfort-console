# ADR 0003: Define SPI Ownership

- Status: Accepted
- Scope: Phase 0--2 reference-board resources

## Context

The LCD, touch controller, and microSD socket are presented as SPI peripherals,
but the board routes them across three physical signal groups. Classic ESP32
provides two general-purpose hardware SPI hosts. Treating “SPI” as one generic
shared resource obscured both the physical topology and the host constraint.

## Decision

- Assign SPI2 exclusively to the ILI9341 display subsystem.
- Assign SPI3 exclusively to the XPT2046 touch subsystem.
- Keep bus setup and device transactions private to their BSP owners.
- Do not initialize the microSD/expansion signal group in the Phase 0--2 BSP.

## Consequences

- LCD and touch use separate hosts and need no cross-bus arbitration.
- Each driver still serializes transactions on its own host/device queue.
- No hardware SPI host remains for the differently wired microSD group.
- Application and validation code cannot initialize either bus independently.

## Future impact

Concurrent microSD support requires an explicit resource redesign. A future
board with LCD and touch on one physical bus would instead initialize that bus
once, register both chip selects, and preserve shared-host serialization inside
its BSP.
