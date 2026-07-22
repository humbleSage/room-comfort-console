# Display and Touch Interface

## Display

- Controller: ILI9341V
- Physical resolution: 240 x 320
- Pixel format: RGB565
- Host: SPI2
- Pixel clock: 20 MHz in the Phase 2 implementation
- Reference transform: `swap_xy=false`, `mirror_x=true`, `mirror_y=false`

The display driver owns the SPI bus, panel I/O handle, panel handle, DMA-capable
transfer memory, and transfer-completion synchronization. LVGL renders through
ESP LVGL Port; application code does not submit panel transactions directly.

## Touch

- Controller: XPT2046
- Host: SPI3
- Acquisition: polling
- PENIRQ: GPIO36 reserved but not enabled in Phase 2
- Production transform: `swap_xy=false`, `mirror_x=true`, `mirror_y=false`

Raw validation disables driver coordinate conversion and exposes only
value-oriented, driver-filtered 12-bit samples through the BSP validation API.
It does not expose the controller handle or SPI transactions to test code.

## Coordinate spaces

The following spaces must not be conflated:

1. XPT2046 raw ADC coordinates.
2. Unit-specific calibrated logical coordinates.
3. LVGL display coordinates.

The calibrated validation artifact maps raw values into portrait logical
coordinates with signed integer arithmetic, nearest-integer rounding, and
clamping. That mapping is validated for one physical unit but is not activated
in the normal production touch path at the Phase 2 checkpoint.

## Orientation policy

The v1 reference build is portrait-only. Rotation requires coordinated display
and touch transforms and belongs in the BSP rather than application code. See
[ADR 0004](../decisions/0004-lock-reference-build-to-portrait.md).
