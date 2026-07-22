# Phase 0--2 Completion Report

## Document control

| Field | Value |
|---|---|
| Status | Complete |
| Completion checkpoint | 2026-07-21 |
| Repository tag | `phase-2` |
| Baseline commit | `0de1778504b911e159d96d9e4588edb10757f20a` |
| Reference board | ShenZhen QDtech E32R28T |
| Logical geometry | Portrait, 240 x 320 |
| Firmware framework | ESP-IDF 5.5.4 |
| Graphics stack | LVGL 9.5.0, ESP LVGL Port 2.8.0~1 |

## Executive summary

Phases 0--2 established a dependable hardware and graphics foundation for the
Room Comfort Console. The work began with a capable but incompletely documented
ESP32 display board and produced a verified hardware map, an explicit BSP
boundary, ILI9341 display initialization, LVGL integration, XPT2046 acquisition,
raw touch characterization, a unit-specific calibration model, and repeatable
standalone validation firmware.

The principal outcome is not only a working display and touch panel. It is a
reusable ownership model: application code is separated from GPIO assignments,
SPI topology, controller handles, display-buffer lifetime, touch sampling, and
backlight implementation.

Two capabilities are intentionally deferred: generalized rotation and
proportional PWM brightness. Their absence is not a Phase 2 failure. Fixing the
reference build to portrait and retaining binary backlight behavior kept the
checkpoint bounded and prevented unvalidated platform changes.

## Scope and evidence boundary

This report records engineering results from the Phase 0--2 development and
validation archive. The repository contains the reusable implementation, test
procedures, acceptance criteria, and curated results. Full serial logs,
photographs, working conversations, and personal development notes remain in a
separate historical archive.

The calibrated mapping is validated for the measured physical unit but is not
activated in the normal production touch path at this checkpoint.

## Phase 0: Platform foundation

### Original objective

Establish the project boundary and a reproducible ESP-IDF baseline without
prematurely adding sensors, application state, networking, persistence, or a
large generic framework.

The product intent was framed independently of the hardware: build a dependable
local console that can eventually sense room conditions, communicate them
clearly, accept touch input, retain settings, and operate locally without
requiring network availability.

### Hardware discovery and board selection

Initial CYD experiments established that the hardware could drive LEDs, sense
inputs, access display and touch devices, and support useful embedded work.
However, “CYD” was not a sufficient board definition. Different boards use
different controllers, revisions, and pin assignments.

One board was identified as the ShenZhen QDtech E32R28T with:

- ESP32-WROOM-32E;
- ILI9341V 240 x 320 display;
- XPT2046 resistive touch controller;
- 4 MB flash;
- multiple onboard and expansion peripherals.

Manufacturer documentation and the board in hand became the authoritative
sources for the hardware map.

### Toolchain baseline

ESP-IDF 5.5.4 was selected and verified through clean build, flash, serial
monitoring, firmware identity output, and repeated reset testing. Dependency
versions and deliberate `sdkconfig.defaults` settings established a
reproducible starting point.

### BSP motivation

The board was capable, but capability did not provide a complete platform
experience. Missing or fragmented documentation left ownership questions about
GPIO, reset wiring, SPI hosts, display memory, touch transforms, and future
peripherals.

The `bsp_cyd` component was established so that:

- physical board facts have one owner;
- application code does not contain raw CYD GPIO assignments;
- hardware initialization and cleanup remain cohesive;
- later board changes can be absorbed below a stable application boundary;
- validation firmware tests the same implementation used by the reference app.

### Phase 0 results

**Successes**

- Reference board and toolchain identified.
- Hardware map and project boundary recorded.
- BSP component boundary created.
- Known-good build, flash, boot, and reset baseline established.

**Failures or friction converted into knowledge**

- Generic CYD pinouts could not be trusted as a board specification.
- Development-environment activation and remote flashing required explicit
  operational verification.
- Documentation uncertainty increased investigation time.

**Unexpected discovery**

The board offered more physical SPI signal groups than the ESP32 could support
as simultaneously independent hardware buses under the intended allocation.
This made resource ownership an architecture question rather than a pin-list
exercise.

## Phase 1: Display and UI foundation

### Display ownership

The BSP display subsystem became the sole owner of SPI2, the ILI9341 panel I/O
and panel handles, reset assumptions, transfer synchronization, and display
cleanup. The LCD reset input was found to be tied to board EN, so the firmware
has no dedicated LCD reset GPIO.

Application code supplies logical geometry and transform values but does not
issue controller commands or manage DMA buffers.

### SPI investigation

The LCD and touch controller were confirmed to use different physical signal
groups. The reference allocation became:

- SPI2 for ILI9341 display transfers;
- SPI3 for XPT2046 touch transfers;
- no persistent hardware host for the differently wired microSD/expansion
  group in the current BSP.

This corrected the imprecise assumption that all onboard SPI devices could be
treated as one generic shared bus.

### Display bring-up

The ILI9341 was initialized through `esp_lcd` at a 20 MHz pixel clock. Direct
full-screen transfers established basic panel communication before introducing
LVGL. Red, green, blue, black, and white patterns provided observable checks for
color order, coverage, addressing, and visible panel defects.

### LVGL integration

LVGL 9.5.0 and ESP LVGL Port 2.8.0~1 were integrated behind the BSP. The display
uses an RGB565 DMA-capable buffer and ESP LVGL Port manages the rendering task
and flush lifecycle.

An initial mirrored display symptom demonstrated that controller orientation,
logical geometry, and touch coordinates could not be assumed to align. The
portrait display transform was established as:

```text
swap_xy = false
mirror_x = true
mirror_y = false
```

LVGL object access from other tasks is protected through BSP lock/unlock
operations. Arbitrary tasks do not directly modify LVGL objects without using
that execution-context contract.

### Validation framework

Display testing established the durable validation pattern used for later
touch work:

- each hardware validation is a standalone ESP-IDF application under `tests/`;
- test code imports and reuses `bsp_cyd`;
- validation-specific BSP operations expose values and behavior, not handles;
- firmware and operator responsibilities are stated separately;
- acceptance criteria and claim limits are recorded before a pass is claimed.

### Phase 1 results

**Successes**

- Direct ILI9341 bring-up completed.
- Five-color validation passed.
- LVGL display registration and UI rendering passed.
- Display-buffer and LVGL execution ownership were established.

**Failures or friction converted into knowledge**

- Initial orientation/mirroring did not match the intended logical surface.
- Transfer completion and buffer lifetime required explicit synchronization.
- A successful SPI call alone could not prove visible color or coverage.

**Unexpected discovery**

The display’s software transform was a separate concern from physical mounting
and later touch transforms. Orientation had to become a coordinated BSP policy.

## Phase 2: Touch, calibration, reboot, and brightness

### Touch acquisition

The XPT2046 controller was integrated on SPI3 through `esp_lcd_touch`. GPIO36
is reserved for PENIRQ, but the Phase 2 reference uses polling. The BSP owns
the controller handle, bus initialization, sampling path, transforms, and LVGL
input registration.

### Raw XPT2046 investigation

A standalone raw four-corner test was created to characterize the panel before
deriving calibration. It records driver-filtered and driver-averaged 12-bit
coordinates before scaling, swapping, mirroring, or unit calibration.

The summarized corner averages were:

| Target | Raw X | Raw Y |
|---|---:|---:|
| Top-left | 3655 | 286 |
| Top-right | 439 | 318 |
| Bottom-left | 3624 | 3557 |
| Bottom-right | 451 | 3518 |

The data showed reversed raw X and normal raw Y. It also showed the expected
operator variation from fingertip placement without indicating controller
failure.

### Calibration derivation

Measurements were taken at targets inset 18 logical pixels from the screen
edges. Paired edge averages were combined and linearly extrapolated to estimated
raw values at the logical edges:

```text
raw left = 3886      raw right = 159
raw top = 87         raw bottom = 3763
logical area = 240 x 320
```

The BSP mapping helper uses signed 64-bit intermediates, deterministic nearest
rounding, direction validation, and clamping. Mapping self-checks run before
hardware initialization in the calibrated validation firmware.

### Calibrated validation

The calibrated four-corner test compared mapped averages with the same target
centers using a +/-15-pixel acceptance window.

| Target | Expected | Actual | Error |
|---|---|---|---|
| Top-left | `(18,18)` | `(18,21)` | `(0,+3)` |
| Top-right | `(222,18)` | `(223,19)` | `(+1,+1)` |
| Bottom-left | `(18,302)` | `(20,299)` | `(+2,-3)` |
| Bottom-right | `(222,302)` | `(222,298)` | `(0,-4)` |

All four targets passed. This validates the candidate for the tested physical
unit; it does not prove full-surface accuracy or universal CYD constants.

### Ten-reboot validation

The calibrated corner workflow was repeated after ten resets. All ten cycles
booted normally, passed mapping self-checks and the four-corner criteria, and
showed no crash, watchdog reset, or unexpected behavior.

This is a resilience result for the standalone calibrated validation firmware.
It is not evidence that production calibration is activated.

### Brightness investigation

The public operation accepts a percentage value, but the implemented backlight
path is digital:

- `0` turns GPIO21 off;
- any value from `1` through `100` turns GPIO21 on.

A requested percentage sweep could not produce meaningful proportional
evidence without first adding PWM behavior. Expanding the BSP solely for that
test would have changed the production platform at the completion boundary.

**Intentional scope limitation. Current hardware interface provides binary
backlight behavior. Proportional PWM brightness remains a future BSP
enhancement.**

### Phase 2 results

**Successes**

- XPT2046 acquisition and LVGL input registration completed.
- Raw no-contact and four-corner behavior validated.
- Unit-specific calibration derived and validated.
- Ten calibrated-test reboot cycles passed.
- Actual backlight behavior was established and documented.

**Failures or friction converted into knowledge**

- Raw ADC values could not be treated as logical coordinates.
- Fingertip placement introduced measurement variation that the procedure had
  to control rather than ignore.
- The percentage-shaped brightness API did not imply proportional output.

**Unexpected discoveries**

- Stable logical coordinates could be produced from visibly variable raw
  resistive-touch samples.
- Stopping the brightness test was the correct validation outcome: an
  identical nonzero sweep would have implied a capability the implementation
  did not possess.

## Validation summary

| Area | Result | Scope |
|---|---|---|
| Toolchain and baseline boot | Pass | ESP-IDF 5.5.4 reference environment |
| Display initialization and colors | Pass | Reference board, full-screen visual checks |
| LVGL rendering | Pass | Portrait validation UI |
| Raw touch acquisition | Pass | Four targets and no-contact behavior |
| Unit-specific calibrated mapping | Pass | Four portrait targets on measured unit |
| Calibrated-test reboot resilience | Pass, 10/10 | Repeated standalone validation initialization |
| Proportional brightness | Deferred | Binary behavior confirmed |

Detailed records are indexed in [Validation](../validation/README.md).

## Deferred capabilities

### Generalized rotation support

The v1 reference build is intentionally locked to portrait. Rotation requires a
single BSP policy coordinating logical geometry, display transform, touch
transform, calibration selection, and validation. It is a future platform
improvement, not a Phase 2 defect.

### Proportional PWM brightness

Binary off/on backlight behavior is the complete Phase 2 contract. A future PWM
implementation must remain BSP-owned and define mapping, frequency, resolution,
task safety, cleanup, and visual acceptance criteria.

## Engineering lessons

- Hardware capability does not equal platform readiness.
- Explicit ownership boundaries are a product-design outcome.
- Missing documentation creates real investigation and verification cost.
- Validation must prove the actual physical claim rather than the apparent API.
- Unit-specific facts must be labeled and kept behind the appropriate boundary.
- Narrow scope decisions protect a trustworthy checkpoint.
- The BSP architecture can be reused beyond this board because applications
  depend on logical services rather than its pinout and controllers.

## Phase 3 entry condition

Phase 3 may build UI behavior against simulated application state while
preserving the Phase 0--2 BSP ownership, portrait geometry, validation
applications, binary backlight contract, and explicit calibration limitations.
