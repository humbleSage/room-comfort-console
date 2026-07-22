# Calibrated Touch Validation

## Objective

Derive and test a portrait mapping for the physical reference unit without
claiming universal CYD calibration or activating it in the production path.

## Calibration candidate

```text
raw X at logical left:    3886
raw X at logical right:    159
raw Y at logical top:       87
raw Y at logical bottom:  3763
logical size:           240 x 320
```

The constants were derived by combining repeatable raw measurements at target
centers inset 18 pixels from the edges, then linearly extrapolating the small
remaining distance to estimated logical edge endpoints.

The BSP mapping operation uses signed 64-bit integer intermediates,
nearest-integer rounding, and clamping to X `0..239` and Y `0..319`. Mapping
self-checks cover endpoints, axis direction, clamping, measured samples, null
arguments, invalid spans, and invalid geometry before hardware initialization.

## Acceptance criteria

A completed attempt passes when both average-coordinate conditions hold:

```text
absolute X error <= 15 pixels
absolute Y error <= 15 pixels
```

Out-of-tolerance attempts are logged, discarded, and repeated after stable
release.

## Recorded result

| Target | Expected | Actual average | Error |
|---|---|---|---|
| Top-left | `(18,18)` | `(18,21)` | `(0,+3)` |
| Top-right | `(222,18)` | `(223,19)` | `(+1,+1)` |
| Bottom-left | `(18,302)` | `(20,299)` | `(+2,-3)` |
| Bottom-right | `(222,302)` | `(222,298)` | `(0,-4)` |

**Pass.** Mapping self-checks passed, and all four physical targets were inside
the +/-15-pixel acceptance window.

## Claim limits

- The constants are unit-specific and portrait-specific.
- Passing four targets does not prove complete-surface accuracy.
- Calibration is not persisted to NVS.
- The calibrated mapper is exercised by the standalone validation firmware but
  is not activated in the normal production touch path at this checkpoint.

See [`tests/touch/calibrated_corner_test/README.md`](../../tests/touch/calibrated_corner_test/README.md)
for the complete derivation, procedure, and retry policy.
