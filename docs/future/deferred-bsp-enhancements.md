# Deferred BSP Enhancements

The following capabilities are intentionally outside the Phase 0--2 completion
boundary. They are future platform improvements, not incomplete work or failed
validation.

## Generalized rotation support

### Why it matters

Other products or mounting arrangements may require landscape orientation,
alternate portrait orientation, or runtime rotation. A reusable BSP should be
able to express those configurations without application-owned coordinate
fixups.

### Why it is deferred

Display and touch transforms are independent, and calibration is tied to a
logical coordinate frame. Adding rotation during initial bring-up would have
multiplied validation cases before one configuration was stable. The reference
build therefore uses a single 240 x 320 portrait orientation.

### Future BSP impact

A generalized implementation should:

- define one public orientation value rather than unrelated flags at call sites;
- derive logical width and height from that orientation;
- coordinate display swap/mirror settings;
- coordinate touch swap/mirror and calibration selection;
- reject unsupported combinations;
- keep all board-specific transform knowledge private;
- provide validation coverage for every supported orientation.

### Future acceptance criteria

- Every supported orientation fills the complete screen without mirroring or
  clipping.
- Touch targets map within the documented tolerance at all four corners.
- Switching or selecting orientation does not expose raw controller details to
  application code.
- Existing portrait behavior remains a regression-tested configuration.

## Proportional PWM brightness

### Current behavior

The BSP owns GPIO21 as an active-high digital backlight output:

- `0%` means off;
- `1%` through `100%` all mean fully on.

The percentage-shaped API reserves room for future behavior but does not
currently provide proportional output.

### Why it is deferred

A meaningful sweep required a new LEDC/PWM implementation, state management,
cleanup path, concurrency policy, and operator validation. Adding a
validation-only PWM mode would have changed the BSP at the completion boundary
without a production requirement.

Intentional scope limitation. Current hardware interface provides binary
backlight behavior. Proportional PWM brightness remains a future BSP
enhancement.

### Future BSP impact

A PWM implementation should keep GPIO and LEDC details private while defining:

- timer/channel ownership and idempotent lifecycle;
- flicker-safe frequency and appropriate duty resolution;
- deterministic `0..100` percentage-to-duty mapping;
- exact off and full-scale behavior;
- task/ISR calling restrictions and serialization;
- failure cleanup and compatibility with existing initialization;
- optional perceptual mapping only if it is an explicit product requirement.

### Future acceptance criteria

- `0%` is electrically off and `100%` is stable full output.
- Intermediate requests produce a monotonic duty-cycle progression.
- No operator-visible flicker occurs across the intended range.
- LVGL and an independent worker remain responsive throughout a non-blocking
  sweep.
- Repeated initialization, updates, and controlled cleanup do not leak or
  conflict with GPIO/LEDC resources.
- Existing application callers retain BSP-owned brightness control.
