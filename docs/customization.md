# Customization

## Change the frame rate

Set `cfg::kFps` in `include/config.h`.

```cpp
constexpr int kFps = 30;
```

The display loop derives a frame interval from this value. A lower frame rate reduces SPI and CPU work; a higher frame rate increases both.

## Change the starting population

Edit `initTank()` in `src/main.cpp`. The tank starts with three fish by default, and the function ensures there are four before adding a jellyfish.

```cpp
while (aquarium->fish_count() < 4) {
    aquarium->add_fish();
}
aquarium->add_fish((int)tank::SP_JELLY);
```

Use an entry from `tank::Species` in `src/core/ascii_tank.h` to force a species:

```cpp
aquarium->add_fish((int)tank::SP_SNAPPER);
```

The tank can hold at most eight fish.

## Switch between ASCII and cartoon style

`initTank()` currently reads the default style:

```cpp
aquarium->set_cartoon(cfg::kDefaultStyle != 0);
```

Set `kDefaultStyle` in `include/config.h`:

- `0`: ASCII/pixel fish
- Any nonzero value: cartoon sprite mode

## Change display pins

Edit `include/board_pins.h`:

```cpp
#define PIN_LCD_SCLK 18
#define PIN_LCD_MOSI 23
#define PIN_LCD_MISO 19
#define PIN_LCD_CS   26
#define PIN_LCD_DC   27
#define PIN_LCD_RST  33
#define PIN_LCD_BL   25
```

Keep the SPI pins physically connected to the corresponding ST7789 pins. Backlight logic is active high.

## Change color or display orientation

Display rotation and inversion are configured in `initDisplay()` in `src/main.cpp`:

```cpp
tft.init(LCD_W, LCD_H);
tft.setRotation(0);
tft.invertDisplay(true);
```

Changing rotation may require updating layout assumptions because the software canvas is intentionally fixed at 240 x 240.

## Change jellyfish behavior

Jellyfish constants live in `src/core/ascii_tank.cpp`:

- `kJELLY_DRIFT`: horizontal cruising speed
- `kJELLY_BOB`: vertical sine-wave motion
- `kJELLY_RISE`: contraction impulse
- `kJELLY_FLOW_K`: response to stirred water
- `kJELLY_Y_MAX`: lower vertical movement boundary
- `kJELLY_TENT_N` and `kJELLY_TENT_GAP`: tentacle count and spacing

The related implementation is `Tank::step_jelly()` and the jellyfish tentacle renderer.

## Modify fish species

The species definitions are in `Tank::species_def()` in `src/core/ascii_tank.cpp`. Each entry defines:

- Stable species key
- ASCII glyph
- Primary color
- Base speed
- Greed
- Behavior archetype
- Optional glow strength and accent color

Species identifiers and keys are declared in `src/core/ascii_tank.h`. If adding a species, update the `Species` enum, species definition table, species key table, and Chinese/cartoon name mappings consistently.
