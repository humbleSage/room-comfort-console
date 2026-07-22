# Raw Touch Validation

## Objective

Characterize XPT2046 behavior at four repeatable portrait targets before
deriving calibration values. The test had to preserve BSP ownership and report
raw values without applying logical coordinate transforms.

## Method

The standalone raw-corner firmware:

- leaves the screen untouched for an initial no-contact observation;
- presents four target centers at `(18,18)`, `(222,18)`, `(18,302)`, and
  `(222,302)`;
- requires three valid polls to qualify contact;
- collects 25 samples at 40 ms intervals;
- requires three no-contact polls to qualify release;
- rejects short or incomplete presses rather than combining attempts.

“Raw” means driver-filtered and driver-averaged 12-bit XPT2046 ADC coordinates
before coordinate scaling, swapping, mirroring, or unit calibration.

## Recorded averages

| Target | Raw X average | Raw Y average |
|---|---:|---:|
| Top-left | 3655 | 286 |
| Top-right | 439 | 318 |
| Bottom-left | 3624 | 3557 |
| Bottom-right | 451 | 3518 |

The results showed that raw X is reversed relative to logical portrait X, while
raw Y increases from top to bottom. Corner clusters were sufficiently separated
and repeatable to support calibration derivation.

## Responsiveness

Under the 40 ms polling policy, contact qualification was approximately 80 ms,
sample collection approximately 1.02 seconds, and stable release qualification
80 ms. No failed reads were recorded in the summarized run. The operator judged
target response acceptable for intended UI use.

## Result

**Pass.** All four targets produced valid, differentiated raw samples and
explicit no-contact behavior. The test recorded measurements only; it did not
judge them against logical target coordinates or apply calibration.

## Claim limits

- Finger placement affects raw averages and is part of the operator-assisted
  measurement uncertainty.
- Poll timing describes this validation policy, not every possible UI workload.
- Four corners do not characterize every location or pressure level.

See [`tests/touch/raw_corner_test/README.md`](../../tests/touch/raw_corner_test/README.md)
for the complete procedure.
