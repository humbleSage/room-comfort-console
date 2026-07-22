# ADR 0004: Lock the Reference Build to Portrait

- Status: Accepted for the v1 reference build
- Scope: Display, touch, validation, and UI coordinates

## Context

Display rotation and touch rotation are independent transformations. Supporting
arbitrary orientation before the reference geometry was stable would multiply
calibration, validation, and UI-layout cases.

## Decision

Use a 240 x 320 portrait logical surface for the reference build. Keep the
coordinated display and touch transforms inside the BSP and do not promise
runtime or generalized rotation in Phase 2.

## Consequences

- Display, touch targets, calibration, and evidence share one coordinate frame.
- Phase 2 can make precise validation claims.
- Landscape layouts and rotation transitions are outside the reference scope.
- Application code must not compensate for orientation with board-specific
  coordinate transforms.

## Future impact

Generalized rotation should be a BSP capability with a single orientation
contract that updates display transforms, touch transforms, logical geometry,
and calibration selection together.
