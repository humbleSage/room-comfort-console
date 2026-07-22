# Architecture Decision Records

These records capture decisions that materially shaped the Phase 0--2
baseline. They explain the context and tradeoffs without reproducing the full
development journal.

| ADR | Decision | Status |
|---|---|---|
| [0001](0001-select-e32r28t-reference-board.md) | Select the QDtech E32R28T reference board | Accepted |
| [0002](0002-establish-bsp-hardware-boundary.md) | Establish a BSP hardware boundary | Accepted |
| [0003](0003-define-spi-ownership.md) | Assign and isolate SPI ownership | Accepted |
| [0004](0004-lock-reference-build-to-portrait.md) | Lock the reference build to portrait | Accepted for reference build |
| [0005](0005-use-unit-specific-touch-calibration.md) | Validate unit-specific touch calibration | Accepted for validation |
| [0006](0006-defer-proportional-pwm-brightness.md) | Defer proportional PWM brightness | Deferred enhancement |

An accepted decision can still be revisited when its stated context changes.
Future changes should amend or supersede a record rather than silently changing
the rationale.
