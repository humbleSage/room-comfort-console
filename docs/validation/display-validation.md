# Display and LVGL Validation

## Scope

The display validation proves ILI9341 initialization, full-screen transfers,
color ordering, addressing, visible coverage, portrait orientation, and LVGL
rendering on the reference board.

## Full-screen color test

The standalone `tests/display/color_test` application initializes the display
through the BSP without starting LVGL or touch. It presents this sequence once:

1. red;
2. green;
3. blue;
4. black;
5. white.

Each completed color transfer remains visible for ten seconds. Firmware waits
for transfer completion, and the operator inspects the full panel, edges,
corners, color order, clipping, stale pixels, tearing, flicker, and gradients.

### Result

**Pass.** All five colors completed and appeared in the expected order with
full-screen coverage. The final white screen remained stable. The test also
helped distinguish data-transfer correctness from the later LVGL transform.

### Claim limit

This is an operator-observed functional check, not colorimetric calibration or
a long-duration panel reliability test.

## LVGL integration

The normal BSP path registers the ILI9341 panel with ESP LVGL Port using an
RGB565 DMA-capable buffer and creates a portrait validation screen. Visible
text and border geometry confirmed that LVGL rendered through the BSP-owned
panel path.

An initial horizontal mirroring symptom was investigated and corrected by the
reference display transform:

```text
swap_xy = false
mirror_x = true
mirror_y = false
```

### Result

**Pass.** LVGL initialized, registered the display at 240 x 320, rendered the
validation UI, and retained display ownership inside the BSP.

### Claim limit

This proves the Phase 2 integration and reference orientation. It does not
validate arbitrary rotation, complex application screens, extended runtime, or
future UI state handling.

## Reproduction

See [`tests/display/color_test/README.md`](../../tests/display/color_test/README.md)
for the exact build, flash, operator, and evidence procedure.
