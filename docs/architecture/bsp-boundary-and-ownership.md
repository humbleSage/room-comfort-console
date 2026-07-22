# BSP Boundary and Ownership

## Ownership rule

Every hardware resource and execution context has one responsible owner. The
application composes services; it does not bypass the BSP to manipulate board
resources.

| Resource | Owner | Callers may receive |
|---|---|---|
| LCD GPIO and SPI2 | BSP display subsystem | Success/failure and rendered output |
| ILI9341 panel I/O and panel handles | BSP display subsystem | No hardware handles |
| Display DMA/transfer buffers | BSP display or LVGL integration | No buffer pointers |
| Touch GPIO and SPI3 | BSP touch subsystem | Logical or validation sample values |
| XPT2046 handle | BSP touch subsystem | No controller handle |
| LVGL display/input registration | BSP LVGL subsystem | LVGL service through the BSP contract |
| LVGL execution lock | ESP LVGL Port, exposed by BSP | `bsp_cyd_lock()` / `bsp_cyd_unlock()` |
| Backlight GPIO | BSP backlight subsystem | A percentage-shaped request with documented binary behavior |
| Calibration mapping operation | BSP touch mapping | Raw values in, logical point out |

## SPI ownership

LCD and touch use separate physical signal groups:

- SPI2: ILI9341 on GPIO14/13/12 with CS GPIO15.
- SPI3: XPT2046 on GPIO25/32/39 with CS GPIO33.

Each BSP subsystem initializes its host once, registers its own device, and
releases its host during controlled teardown. Because the devices use separate
hosts, display and touch do not require a shared mutex for cross-device bus
arbitration. Each ESP-IDF driver still owns serialization of transactions on
its own host and device queue.

The microSD and expansion connector share a third physical signal group on
GPIO18/19/23. They are not initialized because SPI2 and SPI3 are already
allocated. This is a platform resource limitation, not an unrecorded pinout.

## Display memory and transfer ownership

In normal operation, LVGL and ESP LVGL Port manage draw-buffer lifetime and
submit transfers through `esp_lcd`. The application creates and changes LVGL
objects but does not manage panel RAM, DMA buffers, or transfer callbacks.

```text
Application UI change
        -> LVGL rendering
        -> LVGL draw buffer
        -> ESP LVGL Port flush
        -> esp_lcd panel transfer
        -> ILI9341 display RAM
```

The standalone color validator intentionally bypasses LVGL. The BSP validation
routine allocates a temporary DMA-capable stripe buffer, waits for every
transfer-completion callback, and releases the buffer after the test.

## LVGL execution ownership

ESP LVGL Port owns the LVGL task. Application or validation tasks that modify
LVGL objects must acquire the BSP lock for only the LVGL operations and release
it before delays, logging, touch collection, or other hardware work.

This prevents arbitrary tasks from modifying LVGL objects concurrently with
rendering or input processing.

## Validation boundary

Validation firmware may request narrow BSP validation operations and receive
plain values. It may not duplicate pin assignments, initialize SPI directly,
or retrieve private display/touch handles. This keeps diagnostic firmware from
becoming a second, divergent board implementation.

## Consequence

The BSP absorbs changes in board revision, controller driver, calibration
storage, rotation policy, or backlight implementation. Application code should
continue to express product behavior rather than board mechanics.
