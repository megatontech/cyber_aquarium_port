# Cyber Aquarium

Cyber Aquarium is a standalone ESP32 aquarium demo for a 240 x 240 ST7789 TFT display. It combines a real-time software simulation with software RGB565 rendering, then streams each complete frame to the display over SPI.

The firmware is designed to run without a filesystem or network connection. It includes the aquarium engine, font data, cartoon sprites, graphics primitives, display configuration, and frame timing in the flash image.

**Display:** 240 x 240 pixels, RGB565, 30 FPS target

**Controller:** ESP32-WROOM-32 / ESP32-D0WD-V3, 240 MHz dual-core

**Framework:** Arduino through PlatformIO

**Flash:** 4 MB
**Output:** SPI, serial diagnostics at 115200 baud

The main PlatformIO project is [`cyber_aquarium_port/`](cyber_aquarium_port/). On startup it presents four ordinary fish and one glowing jellyfish.

---

## Table of contents

- [Features](#features)
- [What you see](#what-you-see)
- [System overview](#system-overview)
- [Hardware](#hardware)
- [Quick start](#quick-start)
- [Building and flashing](#building-and-flashing)
- [Flash memory layout](#flash-memory-layout)
- [Runtime behavior](#runtime-behavior)
- [Species and rendering modes](#species-and-rendering-modes)
- [Project structure](#project-structure)
- [Configuration reference](#configuration-reference)
- [Troubleshooting](#troubleshooting)
- [Documentation and license](#documentation-and-license)

## Features

| Area | Included behavior |
|---|---|
| Rendering | 240 x 240 RGB565 canvas, 24 x 18 logical character grid, clipping, gradients, alpha blending, lines, circles, rectangles, bitmap text, and grid glyphs |
| Animation | Target 30 FPS, deadline-based timing, delta-time simulation, and slow-frame catch-up protection |
| Characters | 17 species and creature types: 16 fish/seahorse types plus a jellyfish |
| Visual styles | Character-based ASCII/pixel rendering and generated cartoon sprites |
| Aquarium scene | Water plants, sand, bubbles, dust, pellets, sand puffs, hearts, flowing water, and a crab |
| Creature behavior | Cruising, resting, bursting, sleeping, hunger, feeding, petting, bumping, scare reactions, and collision avoidance |
| Jellyfish behavior | Slow drift, vertical bobbing, pulsing glow, breathing contraction, edge avoidance, and water-flow carry |
| Memory | Contiguous framebuffer fast path or independent 480-byte row allocation fallback |
| Diagnostics | Free heap, largest heap block, framebuffer mode, fish count, FPS, and startup status over serial |

## What you see

The logical simulation is mapped onto a 240 x 240 pixel display:

```text
  0px               12px                             228px           240px
   |                 |                               |                |
   |<---- 216px water and scene area (24 x 9px) ---->|                |
   |                                                               |
   |  24 logical columns x 18 logical rows                        |
   |  9px x 12px per character cell                              |
   |                                                               |
   |  Water: rows 0-15                                           |
   |  Seabed: row 16                                             |
   |  12px left/right padding + 12px top/bottom padding           |
   +---------------------------------------------------------------+
```

The scene is composed in the following order:

```mermaid
flowchart LR
    A[Backdrop and gradient] --> B[Plants and seabed]
    B --> C[Sand, dust, and bubbles]
    C --> D[Pellets and water flow]
    D --> E[Fish and jellyfish]
    E --> F[Crab, hearts, and effects]
    F --> G[240 x 240 RGB565 frame]
    G --> H[ST7789 SPI transfer]
```

## System overview

```mermaid
flowchart TD
    M[main.cpp] -->|setup| FB[Framebuffer allocation]
    M -->|creates| T[tank::Tank]
    M -->|initializes| LCD[Adafruit ST7789]
    FB --> C[gfx::Canvas]
    T -->|step and render| C
    C -->|240 row pointers| LCD
    LCD -->|SPI pixels| S[240 x 240 ST7789]
    M -->|115200 baud| U[Serial diagnostics]
```

The main code paths are:

| Component | Responsibility |
|---|---|
| `src/main.cpp` | Arduino setup/loop, display initialization, framebuffer allocation, tank population, frame timing, and SPI transfer |
| `src/core/ascii_tank.*` | Aquarium state, creature movement, hunger, feeding, plants, particles, crab, and final scene rendering |
| `src/core/gfx.*` | Clipped RGB565 canvas operations and drawing primitives |
| `src/core/font_gen.*` | Generated bitmap fonts and grid glyph definitions |
| `src/core/cartoon.*` | Runtime cartoon sprite lookup and palette-based drawing |
| `src/core/cartoon_assets.cpp` | Generated frame and palette data |
| `include/board_pins.h` | LCD dimensions and ESP32 pin assignments |
| `include/config.h` | FPS and default firmware settings |

## Hardware

### Recommended components

| Component | Specification |
|---|---|
| MCU | ESP32-WROOM-32 module or compatible ESP32 dev board |
| Flash | 4 MB required by the project partition layout |
| Display | ST7789 TFT, 240 x 240, SPI |
| Logic voltage | 3.3 V for ESP32 GPIO and display interface |
| USB serial bridge | CH340, CP210x, or the board's native USB-to-UART solution |
| Backlight supply | Connect through the board/display arrangement used by the module; firmware enables GPIO25 |
| Cable | USB data cable; a charge-only cable cannot support flashing or serial monitoring |

### ST7789 wiring

| ST7789 signal | ESP32 GPIO | Direction | Purpose |
|---|---:|---|---|
| SCLK / SCL | 18 | ESP32 -> LCD | SPI clock |
| MOSI / SDA | 23 | ESP32 -> LCD | Pixel and command data |
| MISO | 19 | LCD -> ESP32 (optional) | Defined for SPI setup; ST7789 transfer is normally write-only |
| CS | 26 | ESP32 -> LCD | Chip select |
| DC / A0 | 27 | ESP32 -> LCD | Command/data selection |
| RST / RES | 33 | ESP32 -> LCD | Hardware reset |
| BL / LED | 25 | ESP32 -> LCD | Backlight enable; driven high |
| VCC | 3.3 V | Power | Display logic supply |
| GND | GND | Ground | Common ground |

```text
ESP32-WROOM-32                         ST7789 240 x 240
================                         =================
GPIO18 (SCLK) ------------------------- SCLK
GPIO23 (MOSI) ------------------------- MOSI / SDA
GPIO19 (MISO) ------------------------- MISO (optional)
GPIO26 (CS)   ------------------------- CS
GPIO27 (DC)   ------------------------- DC / A0
GPIO33 (RST)  ------------------------- RST / RES
GPIO25 (BL)   ------------------------- BL / LED
3.3V          ------------------------- VCC
GND           ------------------------- GND
```

Double-check the display module's voltage and backlight requirements before connecting power. Pin assignments can be changed in `cyber_aquarium_port/include/board_pins.h`.

## Quick start

From the repository root:

```powershell
cd cyber_aquarium_port
pio run --environment esp32dev
pio run --target upload --environment esp32dev
pio device monitor --baud 115200
```

When PlatformIO is installed as a Python module:

```powershell
py -3.13 -m platformio run --environment esp32dev
py -3.13 -m platformio run --target upload --environment esp32dev
```

Set the correct serial port and upload speed in `cyber_aquarium_port/platformio.ini`:

```ini
upload_port = COM4
upload_speed = 460800
monitor_speed = 115200
```

The serial monitor and firmware use 115200 baud. The upload baud is independently controlled by `upload_speed`.

## Building and flashing

### Build only

```powershell
cd cyber_aquarium_port
pio run --environment esp32dev
```

The generated firmware binary is:

```text
cyber_aquarium_port/.pio/build/esp32dev/firmware.bin
```

### Upload with PlatformIO

Put the board in download mode, then run:

```powershell
pio run --target upload --environment esp32dev
```

### Flash manually with esptool

The application partition begins at `0x10000`:

```powershell
py -3.13 -m esptool --chip esp32 --port COM4 --baud 460800 `
  --before no-reset --after hard-reset write-flash -z `
  0x10000 .pio\build\esp32dev\firmware.bin
```

For a typical ESP32, download mode is selected by holding BOOT/IO0 while pressing and releasing EN/RST.

### Windows automation

The repository includes [`cyber_aquarium_port/flash.ps1`](cyber_aquarium_port/flash.ps1). It builds the firmware, waits for download mode, tries the flash up to three times, and prints startup logs.

```powershell
$env:PORT = "COM7"
.\cyber_aquarium_port\flash.ps1
```

For the manual boot-mode procedure and detailed Windows troubleshooting, use [`cyber_aquarium_port/刷入手册.md`](cyber_aquarium_port/刷入手册.md).

## Flash memory layout

The 4 MB flash layout is defined in `cyber_aquarium_port/partitions.csv`:

| Region | Offset | Size | Purpose |
|---|---:|---:|---|
| NVS | `0x9000` | 20 KB (`0x5000`) | Non-volatile preference/storage region |
| Factory application | `0x10000` | 3 MB (`0x300000`) | Firmware binary and constants |

```text
4 MB flash
+--------------------------------------+
| Bootloader and partition metadata    |
+----------------+---------------------+
| NVS 20 KB      | 0x9000 - 0xEFFF     |
+----------------+---------------------+
| App 3 MB       | 0x10000 - 0x30FFFF |
+--------------------------------------+
```

The project configures DIO flash mode and a 40 MHz flash clock:

| Setting | Value |
|---|---|
| Board | `esp32dev` |
| Platform | Espressif32 6.9.0 |
| Framework | Arduino |
| CPU | 240 MHz |
| Flash size | 4 MB |
| Flash mode | DIO |
| Flash clock | 40 MHz |

## Runtime behavior

### Frame loop

The aquarium loop keeps a display deadline while allowing long frames to catch up safely:

```mermaid
flowchart TD
    A[Read millis] --> B[Calculate delta time]
    B --> C{Delta outside 1 ms-120 ms?}
    C -->|Clamp| D[Clamp to safe range]
    C -->|Normal| E[Keep delta]
    D --> F[Step aquarium simulation]
    E --> F
    F --> G[Render scene to Canvas]
    G --> H[Set ST7789 address window]
    H --> I[Push 240 row buffers]
    I --> J[Wait until next frame deadline]
    J --> A
```

The target frame interval is:

```text
frame interval = 1000 ms / kFps
30 FPS -> approximately 33.33 ms per frame
```

The loop clamps small or large deltas to reduce unstable animation after scheduling interruptions.

### Framebuffer allocation

The software canvas requires 115200 pixel bytes:

```text
240 width x 240 height x 2 bytes/pixel = 115200 bytes
```

There are two allocation paths:

| Path | Allocation | Row pointers | Result |
|---|---|---|---|
| Contiguous fast path | 115200-byte block plus 240-pointer table | Each row points into the block | Lowest per-frame row setup |
| Per-row fallback | 240 independent 480-byte row blocks plus 240-pointer table | Each row owns a separate heap block | Works around heap fragmentation |

Typical startup output:

```text
[fb] contiguous ok
[cyber-aquarium] fish=5 fps=30 per_row=0
```

Or:

```text
[fb] per-row ok
[cyber-aquarium] fish=5 fps=30 per_row=1
```

`per_row=1` means the fallback worked and is not an allocation failure. If neither path succeeds, setup prints `[fatal] framebuffer allocation failed` and stops in a safe delay loop.

### Display transfer

The firmware starts an ST7789 write, selects the full 240 x 240 window, sends all 240 rows with `writePixels`, and ends the write transaction. In per-row fallback mode, each row is still sent in display order as a separate row block.

## Species and rendering modes

### ASCII/pixel mode

ASCII/pixel mode is the default style. It uses grid glyphs, species-specific ASCII bodies, and optional glow or accent colors.

| Species key | Chinese name | Behavior archetype | Visual/growth notes |
|---|---|---|---|
| `green` | 绿宝石 | Calm | Standard fast fish |
| `dart` | 蓝飞镖 | Shy | Fast, compact body |
| `puff` | 粉河豚 | Still | Slow base speed |
| `emperor` | 皇帝鱼 | Calm | Longer display glyph |
| `violet` | 紫罗兰 | Calm | Purple accent |
| `snapper` | 红鲷 | Clown-like | Friendly/default red fish |
| `wrasse` | 橙隆头 | Clown-like | Orange and highly responsive |
| `glider` | 青滑翔 | Clown-like | Teal, smooth motion |
| `indigo` | 靛蓝鱼 | Calm | Violet-blue body |
| `lilac` | 紫丁香 | Still | Soft purple body |
| `tetra` | 霓虹灯 | Calm | Compact neon display |
| `minnow` | 黄金鲦 | Shy | Small, fast yellow fish |
| `jelly` | 发光水母 | Still | No feeding or starvation; pulsing glow and tentacles |
| `angel` | 热带神仙鱼 | Calm | Yellow body with blue accent |
| `lantern` | 发光灯笼鱼 | Shy | High glow strength |
| `butterfly` | 蝴蝶鱼 | Calm | Pink butterfly-like glyph |
| `seahorse` | 小海马 | Still | Small, slow seahorse |

Species definitions are in `Tank::species_def()` in `src/core/ascii_tank.cpp`.

### Cartoon mode

Set `kDefaultStyle` to a nonzero value in `include/config.h` to use cartoon sprites. Species are mapped to generated sprites such as clownfish, zebra fish, angels, tetras, goldfish, manta, jellyfish, and seahorse.

Cartoon sprites are stored in `src/core/cartoon_assets.cpp` and exposed through `cartoon::sprite()`. The renderer supports frame selection, horizontal flipping, shading, and overall alpha.

## Project structure

```text
cyber_aquarium_port/
├── include/
│   ├── board_pins.h             LCD pin map and 240 x 240 dimensions
│   └── config.h                 FPS, brightness, style, and firmware version
├── src/
│   ├── main.cpp                 Arduino lifecycle and ST7789 frame transfer
│   └── core/
│       ├── ascii_tank.h/.cpp    Aquarium model and render engine
│       ├── cartoon.h/.cpp       Palette sprite renderer
│       ├── cartoon_assets.cpp   Generated sprite and palette tables
│       ├── font_gen.h/.c        Generated grid and bitmap font data
│       └── gfx.h/.cpp           RGB565 canvas and graphics primitives
├── platformio.ini               Espressif32/Arduino build configuration
├── partitions.csv               NVS and factory application layout
├── flash.ps1                    Windows build, flash, and serial-log helper
└── 刷入手册.md                  Detailed Chinese flashing guide

docs/
├── architecture.md              Code flow and memory design
└── customization.md             Configuration and species extension guide
```

## Configuration reference

All primary defaults are in `include/config.h`:

| Setting | Default | Meaning |
|---|---:|---|
| `kFps` | 30 | Target simulation and display frame rate |
| `kDefaultBrightness` | 100 | Reserved/default brightness level |
| `kDefaultStyle` | 0 | 0 selects ASCII/pixel mode; nonzero selects cartoon mode |
| `kDefaultTransform` | 0 | Reserved/default transform setting |
| `kFwVersion` | `1.0.0-port` | Firmware version label |

Common customizations:

| Goal | File |
|---|---|
| Add/remove starting fish | `src/main.cpp`, `initTank()` |
| Change frame rate | `include/config.h`, `kFps` |
| Change display pins | `include/board_pins.h` |
| Change screen rotation/inversion | `src/main.cpp`, `initDisplay()` |
| Change jellyfish drift or tentacles | `src/core/ascii_tank.cpp`, `kJELLY_*` constants |
| Change a species shape or color | `Tank::species_def()` in `src/core/ascii_tank.cpp` |
| Change upload COM port | `platformio.ini`, `upload_port` |

See [`docs/customization.md`](docs/customization.md) for the detailed change points.

## Troubleshooting

| Symptom | Likely cause | Check or fix |
|---|---|---|
| Board is not detected | Wrong COM port, charge-only cable, or driver missing | Install/verify CH340 or CP210x driver and select the correct USB port |
| Upload cannot enter download mode | BOOT/IO0 timing or reset state | Hold BOOT/IO0, press and release EN/RST, keep BOOT held while starting upload |
| Upload timeout or CRC error | Baud too high or unstable USB serial link | Reduce `upload_speed` to 460800 or 115200 and retry |
| Screen remains black | Wiring, power, or backlight | Check VCC/GND, CS/DC/RST/SCLK/MOSI, and pull GPIO25 high |
| Colors look inverted | ST7789 panel orientation or inversion setting | Toggle `tft.invertDisplay(true/false)` in `initDisplay()` |
| Wrong or rotated view | Rotation setting | Adjust `tft.setRotation(0)` and verify the 240 x 240 canvas assumptions |
| Serial log is unreadable | Wrong baud or port | Use 115200 baud and select the board COM port |
| `[fatal] framebuffer allocation failed` | Heap cannot satisfy the row table or row allocations | Restart; reduce heap fragmentation; verify a 4 MB ESP32 build |
| `per_row=1` startup log | Normal fallback framebuffer allocation | No fault; the per-row path is valid |

### Startup log checklist

```text
Serial: 115200 baud
Framebuffer: contiguous ok OR per-row ok
Fish count: 5
FPS: 30
Per-row fallback: 0 = contiguous, 1 = per-row
```

The expected initial population is four fish and one jellyfish.

## Documentation and license

- [`docs/architecture.md`](docs/architecture.md) - startup, rendering, simulation, and memory architecture
- [`docs/customization.md`](docs/customization.md) - practical configuration and species extension notes
- [`cyber_aquarium_port/刷入手册.md`](cyber_aquarium_port/刷入手册.md) - detailed Windows flashing guide

This project is licensed under the [MIT License](LICENSE).
