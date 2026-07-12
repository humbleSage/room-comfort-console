# Room Comfort Console

An ESP32-based environmental monitoring console built as a long-term embedded systems learning project.

The goal is to create a reusable reference architecture combining:

- ESP32 firmware development
- ESP-IDF
- FreeRTOS
- LVGL user interfaces
- touch interaction
- environmental sensing
- MQTT communication
- Home Assistant integration

The project is intentionally developed as a complete embedded system rather than a collection of isolated examples.

---

## Current Status

**Phase:** Phase 1 - Freeze the Platform and Understand the Board

**Firmware Version:** 0.1.0

**ESP-IDF Version:** 5.5.4

**Target:** Classic ESP32

---

## Hardware

### Display Console

Board:

- LCDWIKI E32R28T / E32N28T
- ESP32-WROOM-32E
- ILI9341 display controller
- 2.8 inch 240x320 TFT display
- Resistive touch controller
- 4 MB flash

Note:

This project uses a non-standard CYD variant. Generic ESP32-2432S028R pin definitions should not be assumed.

Board-specific hardware details are isolated in:

```
components/bsp_cyd/
```

---

## Development Environment

Primary development workflow:

```
CLion
    |
    | Remote Toolchain
    |
core-dev
    |
    | ESP-IDF 5.5.4
    |
ESP32 Board
```

The board is connected directly to `core-dev` for flashing and serial monitoring.

---

## Build / Flash / Monitor

Activate ESP-IDF:

```bash
get_idf55
```

Build:

```bash
idf.py build
```

Flash and monitor:

```bash
idf.py -p /dev/ttyUSB0 flash monitor
```

---

## Project Structure

```
room-comfort-console/

├── main/
│   └── Application entry point
│
├── components/
│   └── bsp_cyd/
│       └── Board-specific hardware support
│
├── docs/
│   └── Hardware documentation and design notes
│
├── sdkconfig.defaults
└── CMakeLists.txt
```

---

## Architecture Goals

The project follows these principles:

- Hardware-specific knowledge belongs in board support components.
- Application logic should not depend on raw GPIO definitions.
- UI code should not directly own application state.
- Sensors should communicate through defined interfaces.
- Network availability should enhance the system without being required for local operation.
- Every subsystem should have a clear owner.

---

## Current Features

Completed:

- [x] ESP-IDF 5.5.4 environment
- [x] Remote CLion development workflow
- [x] Build and flash pipeline
- [x] Serial monitoring
- [x] Board identification
- [x] Board revision documentation
- [x] Firmware version reporting
- [x] Firmware information structure
- [x] Initial BSP component
- [x] Initial board pin definitions

---

## Current Boot Information

The firmware reports:

- Project name
- Firmware version
- Build date/time
- ESP-IDF version
- Chip revision
- Core count
- Reset reason
- Heap statistics

---

## Planned Features

Future phases:

- Display driver integration
- Backlight control
- Touch interface
- LVGL UI framework
- Simulated application state
- BME280 environmental sensing
- FreeRTOS task architecture
- Persistent settings
- MQTT communication
- Home Assistant integration

---

## Deliberate Exclusions

The first reference release will avoid:

- Cloud dependency
- Overly complex networking
- Unnecessary sensors
- Large-scale automation features
- Multiple hardware platforms
- Premature optimization

The goal is a stable, understandable embedded system.

---

## Notes

This project is being developed as a learning artifact and future reference platform.

The emphasis is not only on making the device work, but on understanding:

- why the architecture exists,
- where responsibilities belong,
- how hardware and software boundaries are maintained,
- and how a small embedded system grows without becoming fragile.
