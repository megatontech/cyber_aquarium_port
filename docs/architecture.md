# Architecture

## Startup and frame loop

`src/main.cpp` owns the firmware lifecycle:

1. Start the serial monitor.
2. Report free heap and the largest free block.
3. Allocate an RGB565 framebuffer as a contiguous block or as separate rows.
4. Build a `gfx::Canvas` row-pointer view over the framebuffer.
5. Construct `tank::Tank`, initialize the ST7789 display, and seed the aquarium.
6. Step the aquarium simulation and render it at the configured FPS.
7. Push all 240 rows to the LCD through one addressed SPI write window.

The loop caps simulation delta time at 120 ms and uses a frame deadline with catch-up behavior. It avoids a slow simulation thread freezing the configured 30 FPS schedule.

## Rendering

`gfx::Canvas` is a 240 x 240 row-pointer framebuffer. It provides clipped rectangles, gradients, lines, circles, alpha blending, text, and 5 x 7 grid glyphs.

The drawing and rendering layers are:

- `gfx.*`: pixel primitives, RGB565 conversion, blending, and clipped Canvas operations.
- `font_gen.*`: generated bitmap font and grid glyph data.
- `cartoon.*` / `cartoon_assets.cpp`: generated indexed palette sprites and frame drawing.
- `ascii_tank.*`: aquarium entities and the main scene renderer.
- `main.cpp`: display integration and software-to-SPI frame transfer.

The aquarium grid is 24 columns by 18 rows. Each cell is 9 x 12 pixels, with 12-pixel padding on the 240-pixel canvas.

## Aquarium simulation

`tank::Tank` owns fish, water plants, bubbles, dust, pellets, sand puffs, hearts, and a crab. It updates a fixed logical grid and smooth sub-cell positions.

Important public operations include:

- `begin()` / `snapshot()` for initialization and state capture
- `step()` for one simulation update
- `render()` for one scene render
- `add_fish()` / `remove_fish()` / `release_fish()` for population management
- `feed_at_px()` / `feed_handful()` for pellet spawning
- `click_at_px()` / `cursor_px()` for interaction
- `clear_water()` and `rescape()` for scene changes
- `stir()` for flow disturbances

Fish behavior is determined by species definition and one of four movement archetypes: calm, shy, still, or clown-like. Saturation drains over time and affects hunger, movement, and appearance.

Jellyfish are treated as non-feeding creatures. They drift slowly, bob vertically, pulse, and carry along with temporary water flow; they do not wrap around screen edges.

## Memory

The normal framebuffer is `240 * 240 * 2 = 115200` bytes. An additional pointer table holds 240 row pointers.

Fast path:

```text
framebuffer -> rowPtrs[0..239] -> contiguous display rows
```

Fallback path:

```text
rowPtrs[0..239] -> independently allocated 480-byte rows
```

The fallback avoids a single large heap allocation but requires separate row writes in the push loop.

## Build configuration

`platformio.ini` selects:

- ESP32 dev board
- Arduino framework
- ESP32 PlatformIO 6.9.0
- 4 MB flash with a custom partition table
- 240 MHz CPU clock
- 40 MHz flash clock
- 115200 serial monitor
- Adafruit GFX and ST7789 libraries

`partitions.csv` provides a 24 KB NVS partition and a 3 MB factory application partition.
