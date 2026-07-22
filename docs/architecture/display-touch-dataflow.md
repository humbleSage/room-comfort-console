# Display and Touch Data Flow

## Normal display path

```text
Application state or UI request
        -> LVGL object update under BSP lock
        -> LVGL render into RGB565 draw buffer
        -> ESP LVGL Port flush callback
        -> esp_lcd panel I/O
        -> SPI2 transfer
        -> ILI9341 display RAM
```

The configured LVGL buffer is 32 rows high, DMA-capable, byte-swapped for the
panel transfer, and owned by the LVGL integration layer. Application code does
not retain or mutate that buffer.

## Normal touch path

```text
Physical contact
        -> XPT2046 conversion
        -> SPI3 transaction
        -> esp_lcd_touch read/filter path
        -> configured touch transform
        -> ESP LVGL Port input callback
        -> LVGL pointer event
        -> application UI behavior
```

The Phase 2 production path uses polling and a fixed mirror-X transform. GPIO36
is reserved for PENIRQ but not enabled.

## Raw validation path

```text
Physical contact
        -> XPT2046 conversion
        -> driver filtering/averaging
        -> BSP raw-validation read
        -> value-only sample
        -> standalone corner-test statistics
```

For this test, driver conversion to logical coordinates is disabled and touch
transforms are disabled. “Raw” therefore means driver-filtered and
driver-averaged 12-bit ADC coordinates before scaling, swapping, mirroring, or
unit calibration. It does not mean an individual ADC conversion.

## Calibrated validation path

```text
BSP raw sample
        -> unit-specific integer mapping
        -> clamp to 240 x 320 logical area
        -> compare average with target center
        -> PASS or RETRY
```

The mapping uses four estimated raw edge endpoints for the tested unit. Raw X
decreases from logical left to right; raw Y increases from logical top to
bottom. The operation uses signed 64-bit intermediates and deterministic
nearest-integer rounding.

This path validates a calibration candidate without installing it into the
normal production touch path.

## Backlight path

```text
Application percentage request
        -> BSP backlight operation
        -> 0: GPIO21 low
        -> 1..100: GPIO21 high
```

The API shape leaves room for future proportional brightness, but Phase 2
deliberately implements binary behavior only. Application code does not own
GPIO21 or any future LEDC/PWM configuration.
