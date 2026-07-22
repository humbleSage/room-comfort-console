# Phase 0--2 Engineering Lessons

## Hardware capability does not equal platform readiness

The E32R28T could display graphics, read touch, and expose useful peripherals,
but those capabilities did not arrive as a complete verified BSP for the
selected ESP-IDF/LVGL stack. Platform readiness required a trustworthy hardware
identity, resource allocation, initialization policy, ownership model, and
repeatable evidence.

This distinction is useful beyond the reference board: evaluating hardware
should include the engineering cost of making its capabilities dependable.

## Documentation quality affects development cost

Ambiguous CYD naming, incomplete pin information, and unclear SPI topology did
not make the board unusable. They shifted cost into schematic comparison,
source inspection, controlled experiments, and correction of assumptions.

The appropriate response is to record verified facts, label unverified facts,
and keep board knowledge in one maintained boundary. Documentation is part of
the platform, not an afterthought to working firmware.

## BSP boundaries are product design

The BSP does more than replace GPIO literals with names. It establishes who
owns buses, controller handles, buffers, execution contexts, transforms, and
cleanup. It also defines what application code is forbidden to depend on.

That boundary enables later product work to focus on application state and user
behavior. It also makes the architecture portable: a different board can
replace physical details without exporting them upward.

## Validation must prove the actual claim

Different claims require different evidence:

- transfer completion does not prove visible color or coverage;
- raw touch activity does not prove logical accuracy;
- four calibrated corners do not prove the complete surface;
- a percentage parameter does not prove proportional brightness;
- ten resets of a validation app do not prove every production workload.

The most valuable validation artifact states what firmware proves, what the
operator observes, and where the claim stops.

## Unit-specific facts require explicit scope

Resistive-touch calibration belongs to the measured panel, unit, geometry, and
orientation. Recording that scope prevents a successful local result from
becoming an unsupported universal constant.

The same principle applies to board revisions, reset wiring, resource conflicts,
and future sensor installation.

## Narrow scope decisions protect progress

Portrait-only operation and binary backlight control are deliberate reference
constraints. They reduce the number of simultaneous variables and allow the
completed baseline to be understood and retested.

Deferral is successful engineering when the current behavior is explicit, the
future seam is preserved, and the omitted capability has its own acceptance
criteria.

## Durable outcome

The main reusable result of Phase 0--2 is the method:

1. identify the real hardware;
2. establish ownership before adding features;
3. isolate board knowledge behind value-oriented interfaces;
4. validate one physical claim at a time;
5. preserve limitations and unexpected discoveries;
6. freeze a known-good checkpoint before expanding the product.
