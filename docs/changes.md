# Changes against upstream Bruce

Base: [`BruceDevices/firmware`](https://github.com/BruceDevices/firmware) `main` @ `00eab49a`.
Everything below is Triada-specific; the rest of the firmware is upstream Bruce.

## 1. Board target — `boards/triada/`

| File | Purpose |
| :-- | :-- |
| `pins_arduino.h` | Complete Triada pin map: shared SPI (SCK 12 / MOSI 11 / MISO 13), CC1101 (CSN 2, GDO0 21), E01 (CSN 10, CE 3), MicroSD (CS 1), IR (TX 17, RX 18), buttons (SEL 44, UP 16, DW 43), ST7789 parallel display, battery ADC (4), `PIN_POWER_ON` (15). `PINS_CONFIG_ID "Triada-TDS3-stock-r2"`. |
| `interface.cpp` | `InputHandler` for three active-LOW buttons to GND, `checkReboot()`, `powerOff()` with deep-sleep wake on `UP`. |
| `triada.ini` | `[env:triada]`: `lilygo-t-display-s3` board, `custom_16Mb.csv`, `-Os`, `REDRAW_DELAY=1`, `-Iboards/triada`, ESP32_Button dependency. |
| `connections.md` | Wiring reference for the carrier board. |

`platformio.ini`: `triada` selected as the only `default_envs` entry; `ESP8266Audio`,
`ESPAsyncWebServer`, `AsyncTCP`, `FastLED` and `RadioLib` pinned to exact versions so
the build is reproducible with the current toolchain.

## 2. Pin-map configuration guard

- `src/core/configPins.cpp`: `/brucePins.conf` now stores `board = PINS_CONFIG_ID`.
  When the saved ID differs from the compiled one (another board, older pin map), the
  file is reset to the Triada defaults instead of overriding compile-time bus pins.
- `PINS_CONFIG_ID` defaults to `DEVICE_NAME` for all other boards.

## 3. UI animations

New setting `bruceConfig.uiAnimations` (`src/core/config.{h,cpp}`, default ON, configs
without the key keep animations ON) with a toggle in
`Config → Display & UI → Animations` (`src/core/menu_items/ConfigMenu.cpp`).
All animation paths are skipped when `isWebUIActive`, so the WebUI screen mirror stays
accurate, and for image/GIF themes.

### Regular lists — `src/core/display.cpp`

- Highlight slide between rows, one-row page scroll (`scrollRow` / pill row in row
  units), and smooth scrolling of the right-edge position indicator.
- Frames are composed in PSRAM sprites (`uiListSprite`) and pushed in one transfer
  through `uiPushSprite()`, cropped to the used region. The final frame stays in the
  sprite (no direct panel repaint afterwards), which removes the black flash at the
  end of a slide and keeps `coord` valid for `displayScrollingText`.
- The indicator strip (5 px) is updated separately so it does not force a full redraw.
- Duration `UI_ANIM_MS = 180 ms`, ease-out curve (`uiEaseOut`), 1 ms frame pacing,
  mid-slide retargeting when a key is pressed again before the slide finishes.

### Submenu carousel — `MENU_TYPE_SUBMENU`

- Slot-based vertical carousel rendered into `uiSubmenuSprite`; fixed the
  `uiSubmenuSlotY()` bug where the top item moved back to the centre.
- Indicator bar glides to the new position, except across list wrap-around.

### Main menu page slide — `src/core/main_menu.cpp`, `include/MenuItemInterface.h`

- Horizontal page slide between menu pages (`mmEnsurePages`, `mmComposePage`,
  `mmPushSlideFrame`, `mmAnimateSlide`, `MainMenu::renderItem`), two full-screen
  PSRAM sprites, vector icons only.
- `MenuItemInterface::syncRotation()` brings cached icon coordinates in sync with the
  current rotation before a page is composed.

### Off-screen rendering hook — `include/tftLogger.h`, `src/core/tftLogger/tftLogger.cpp`

- `tft.setRedirect(TFT_eSPI *)` makes the screen logger forward all drawing
  primitives, string draws and text-state setters to another target while keeping the
  WebUI screen log intact. Used to render main-menu vector icons into sprites.

## 4. Battery gauge

### `src/core/utils.cpp` — `getBattery()`

- Samples the ADC at most once per second; the filtered value is reused in between,
  so redrawing the status bar on every key press cannot flicker the gauge.
- Median of 9 conversions (ignores load spikes from the display and radios).
- 15-point Li-ion discharge curve (3.30 V → 0 %, 4.20 V → 100 %) with linear
  interpolation between points.
- EMA smoothing (α = 0.25) and a 0.75 % dead band around the shown value.
- Result clamped to 1–100 (0 means "no battery" in the status bar).

### `src/core/display.cpp` — `drawBatteryStatus()`

- Clears its whole area before redrawing (no leftovers from the previous bar).
- Terminal nub, three segments, orange at 16–30 %, red at ≤ 15 %.

## 5. Power off & deep sleep

- `boards/triada/interface.cpp` — `powerOff()` configures `UP` (GPIO16) as an RTC
  input with pull-up and arms `esp_sleep_enable_ext0_wakeup(UP_BTN, BTN_ACT)`.
  Only `UP` can wake the device: GPIO16 is an RTC GPIO, GPIO43/44 are not.

## 6. Documentation

- `README.md` (English), `README.ru.md` (Russian), `docs/hardware.md`,
  `docs/build.md`, `docs/credits.md`, `docs/changes.md`, `docs/assets/`.
- `boards/triada/connections.md` updated for the final button mapping.

## 7. Shared SPI bus: CS parking and NRF24 diagnostic

SD (CS 1), CC1101 (CSN 2) and the E01 nRF24 (CSN 10) share SCK 12 / MOSI 11 /
MISO 13. After reset the CC1101 CSN floats, the CC1101 gets selected, drives the
shared MISO line and the E01 looks disconnected ("NRF24 not found") until an RF
app has initialised the CC1101 pins once.

- `boards/triada/interface.cpp` (`_setup_gpio`) parks `SDCARD_CS`,
  `CC1101_SS_PIN` and `NRF24_SS_PIN` HIGH at boot.
- `src/modules/NRF24/nrf_common.cpp` (`nrf_start`) drives the CC1101 CSN HIGH
  before touching the nRF24.
- `src/modules/NRF24/nrf_diag.cpp` + `NRF24 -> SPI Diagnostic` menu entry:
  reads CONFIG/STATUS/SETUP_AW/FIFO_STATUS and a TX_ADDR write/read-back at
  10 MHz / 4 MHz / 1 MHz, repeats with bit-banged SPI, checks the four lines
  with pull-up/pull-down and reads the CC1101 VERSION register.

## Upstream files touched

```
platformio.ini
include/MenuItemInterface.h
include/tftLogger.h
src/core/config.h
src/core/config.cpp
src/core/configPins.cpp
src/core/display.cpp
src/core/main_menu.h
src/core/main_menu.cpp
src/core/menu_items/ConfigMenu.cpp
src/core/menu_items/NRF24.cpp
src/modules/NRF24/nrf_common.cpp
src/modules/NRF24/nrf_common.h
src/core/tftLogger/tftLogger.cpp
src/core/utils.cpp
README.md
```

New files: `boards/triada/*`, `src/modules/NRF24/nrf_diag.cpp`, `README.ru.md`, `docs/*`.
