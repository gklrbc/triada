<p align="center">
  <img src="docs/assets/banner.jpeg" alt="Triada — ESP32-S3 pentest multitool" width="100%">
</p>

<p align="center">
  <a href="README.md"><b>English</b></a> · <a href="README.ru.md">Русский</a>
</p>

<p align="center">
  <img src="https://img.shields.io/badge/MCU-ESP32--S3-0F766E?style=flat-square" alt="ESP32-S3">
  <img src="https://img.shields.io/badge/radio-CC1101%20%C2%B7%20nRF24-1D4ED8?style=flat-square" alt="CC1101 · nRF24">
  <img src="https://img.shields.io/badge/platform-PlatformIO-F5822A?style=flat-square&logo=platformio&logoColor=white" alt="PlatformIO">
  <img src="https://img.shields.io/badge/based%20on-Bruce-0EA5E9?style=flat-square" alt="Based on Bruce">
  <img src="https://img.shields.io/badge/license-AGPL--3.0-7C3AED?style=flat-square" alt="License: AGPL-3.0">
</p>

**Triada** is a handheld pentest multitool built around the **LilyGO T-Display S3 (Basic)** module, a **CC1101** sub-GHz transceiver, an **Ebyte E01-ML01DP5** (nRF24L01P) 2.4 GHz radio, a MicroSD card and an IR blaster, with three external buttons instead of the stock navigation.

The firmware is a custom build of [Bruce](https://github.com/BruceDevices/firmware) with a dedicated `triada` board target, a reworked menu animation engine, a stable battery gauge and a few quality-of-life changes listed below.

---

## Highlights

- **Two radios on one SPI bus** — CC1101 (sub-GHz) and Ebyte E01 (2.4 GHz) share SCK/MOSI/MISO with the MicroSD card; each device has its own chip-select and control pins.
- **Three external buttons** — `SEL`, `UP`, `DW`, wired to GND (active LOW). No encoder, no onboard buttons needed.
- **Smooth UI animations** — list highlight slides, one-row page scrolling, submenu carousel and main-menu page slides. Rendered in PSRAM sprites and pushed in a single transfer per frame.
- **Calm battery gauge** — median-filtered ADC sampling, an NCR18650B (3400 mAh) discharge curve, exponential smoothing and hysteresis; the status bar no longer flickers on key presses, and while USB is plugged the gauge holds the last real cell reading instead of jumping to 100 %.
- **Deep sleep that wakes up** — `UP` sits on GPIO16 (an RTC GPIO) and wakes the device from deep sleep after `POWER OFF`.
- **Everything else from Bruce** — Wi-Fi and BLE tools, RF scan/record/spectrum/bruteforce, nRF24 MouseJack, IR, file manager, JavaScript interpreter, BadUSB, etc.

---

## Hardware

| Component | Role | Interface |
| :-- | :-- | :-- |
| **LilyGO T-Display S3 (Basic)** | ESP32-S3, 16 MB flash, 8 MB PSRAM, 1.9″ ST7789 320×170, USB-C | — |
| **TI CC1101** (E07-M1101D, 8-pin 2×4) | Sub-GHz transceiver, 433 MHz | SPI + GDO0 |
| **Ebyte E01-ML01DP5** | nRF24L01P + PA/LNA, 2.4 GHz, 20 dBm | SPI + CE |
| **MicroSD** | Storage, scripts, saved signals | SPI |
| **IR LED + driver** / optional receiver | IR blaster / learning | GPIO 17 / 18 |
| **3 tactile buttons** | Navigation and select, wired to GND | GPIO 44 / 16 / 43 |
| **18650 Li-ion cell** (NCR18650B, 3400 mAh) | Power; T-Display S3 TP4065 charger, cell sense on GPIO 4 (÷2 divider) | — |

> [!IMPORTANT]
> The Basic (non-Touch) T-Display S3 is required: on the Touch variant GPIO16/17/18/21 are used by the touch panel, and GPIO16 is one of the buttons here. CC1101, E01 and the SD card are **3.3 V only**.

### Wiring

Shared SPI bus:

| Signal | GPIO |
| :-- | :--: |
| SCK | 12 |
| MOSI | 11 |
| MISO | 13 |

Device connections:

| Device | VCC | GND | CS / CSN | Other |
| :-- | :--: | :--: | :--: | :-- |
| CC1101 | 3V3 | GND | 2 | GDO0 → 21, GDO2 — not connected |
| Ebyte E01-ML01DP5 | 3V3 | GND | 10 | CE → 3, IRQ — not connected |
| MicroSD | 3V3 | GND | 1 | — |
| IR LED driver | — | GND | — | TX → 17, optional receiver RX → 18 |
| Buttons | — | GND | — | SEL → 44, UP → 16, DW → 43 |

### Buttons

| Button | GPIO | Header pin from the 43/44 end | Function |
| :-- | :--: | :--: | :-- |
| SEL | 44 | 4 | Select / OK (`BTN_ALIAS "OK"`) |
| UP | 16 | 8 | Previous item, hold to exit a menu |
| DW | 43 | 3 | Next item |

- Buttons switch to **GND**; internal pull-ups are used, no external resistors.
- **Power off**: hold **UP + DW** for ~3 seconds in the main menu.
- **Wake up**: press **UP** (GPIO16 is an RTC GPIO and is configured as the `ext0` wake source). `SEL` on GPIO44 cannot wake the device.
- **GPIO43 is UART0 TX**: the ROM prints boot logs there, which is harmless with a passive button — just don't hold **DW** while flashing or at power-up.

### Header pinout

**Top header** (counted from the 5 V end):

| # | Silkscreen | Function |
| :--: | :--: | :-- |
| 1 | 5V | 5 V — not used |
| 2 | GND | Ground |
| 3 | NC | — |
| 4 | NC | — |
| 5 | 13 | SPI MISO (shared) |
| 6 | 12 | SPI SCK (shared) |
| 7 | 11 | SPI MOSI (shared) |
| 8 | 10 | E01 CSN |
| 9 | 3 | E01 CE |
| 10 | 2 | CC1101 CSN |
| 11 | 1 | MicroSD CS |
| 12 | 3V | 3V3 |

**Bottom header** (counted from the 3V3 end):

| # | Silkscreen | Function |
| :--: | :--: | :-- |
| 1 | 3V | 3V3 |
| 2 | GND | Ground |
| 3 | GND | Ground |
| 4 | NC | — |
| 5 | 16 | UP button |
| 6 | 21 | CC1101 GDO0 |
| 7 | 17 | IR TX (blaster LEDs) |
| 8 | 18 | IR RX (optional receiver) |
| 9 | 44 | SEL button |
| 10 | 43 | DW button |
| 11 | GND | Ground |
| 12 | GND | Ground |

**Not wired / not used on Triada**

- W5500 Ethernet — not fitted (CS unassigned).
- I2C bus — none (`SDA = SCL = -1`).
- GPS / serial UART — none; GPIO43/44 are buttons now.
- Internal module pins: LCD 5–9 and 38–42, 45–48; backlight 38; panel power 15; battery ADC 4; onboard keys 0 and 14; USB 19/20; flash/PSRAM 26–37.

More details: [`boards/triada/connections.md`](boards/triada/connections.md) · [`docs/hardware.md`](docs/hardware.md).

<p align="center">
  <img src="docs/assets/cc1101-pinout.png" alt="CC1101 pinout — top and bottom view" width="49%">
  <img src="docs/assets/e01-pinout.png" alt="Ebyte E01-ML01DP5 pinout — top and bottom view" width="49%">
</p>

---

## Firmware

### Triada additions on top of Bruce

| Area | What was added |
| :-- | :-- |
| **Board support** | New `boards/triada` target: pin map, `interface.cpp`, `triada.ini`. `PINS_CONFIG_ID` resets `/brucePins.conf` when the pin map changes. |
| **Menu animations** | Highlight sliding, smooth one-row page scrolling in regular lists, carousel slide in `MENU_TYPE_SUBMENU`, horizontal page slide in the main menu. Toggle: `Config → Display & UI → Animations`. |
| **Battery gauge** | `getBattery()` samples once per second, takes the median of 9 conversions, maps voltage through an NCR18650B (3400 mAh) discharge curve, smooths with EMA and a 0.75 % dead band. While USB is plugged the power path feeds the ADC from VBUS (~5 V), so the gauge holds the last real cell reading instead of jumping to 100 %. Battery widget clears its whole area before redraw and adds a terminal nub, segments and low-charge colours. |
| **Power** | `powerOff()` uses the `UP` button (GPIO16) as the deep-sleep wake source with the RTC pull-up enabled. |
| **Rendering** | Off-screen sprite composition in PSRAM for menu frames; a redirect hook in `tft_logger` lets the main-menu vector icons render into sprites while keeping the WebUI screen log intact when WebUI is active. |

### Build & flash

Requirements: [PlatformIO](https://platformio.org/) with the `pioarduino` ESP32 platform, USB-C data cable.

```bash
# build firmware + merged image (Bruce-triada.bin)
pio run -e triada

# flash the merged image at offset 0x0
esptool --chip esp32s3 --port COM6 --baud 921600 write_flash 0x0 Bruce-triada.bin
```

- The build produces a merged image `Bruce-triada.bin` (bootloader + partition table + application), ready to flash at `0x0`.
- If `pio run` reports success but `firmware.bin` / `Bruce-triada.bin` still have the old timestamp, remove `.pio/buildcache` and rebuild — PlatformIO's build cache sometimes restores a stale application image.
- PlatformIO's `upload` target may hang on Windows consoles with a non-UTF-8 code page because of esptool's progress bar; flashing with `esptool` directly avoids the issue.
- Library versions are pinned in `platformio.ini` so the build stays reproducible with the current toolchain.

See [`docs/build.md`](docs/build.md) for details and troubleshooting.

### Project layout

| Path | Purpose |
| :-- | :-- |
| `boards/triada/pins_arduino.h` | Triada pin map (SPI, radios, SD, IR, buttons, display) |
| `boards/triada/interface.cpp` | Buttons, input handler, `powerOff()`, `checkReboot()` |
| `boards/triada/triada.ini` | `[env:triada]` PlatformIO environment |
| `boards/triada/connections.md` | Wiring and pin reference |
| `src/core/display.cpp` | Menu animations, sprite composition, battery widget |
| `src/core/utils.cpp` | Battery sampling and filtering |
| `src/core/main_menu.cpp`, `src/core/main_menu.h` | Main-menu page slide animation |
| `include/MenuItemInterface.h` | `syncRotation()` helper used by the page composer |
| `include/tftLogger.h`, `src/core/tftLogger/tftLogger.cpp` | Off-screen rendering redirect hook |
| `src/core/config.h`, `config.cpp`, `configPins.cpp`, `menu_items/ConfigMenu.cpp` | `uiAnimations` option and pin config ID |
| `docs/` | Build notes, hardware notes, credits, changes, README assets |

See [`docs/changes.md`](docs/changes.md) for the full list of changes against upstream Bruce.

---

## Credits & resources

Triada would not exist without these projects and people.

| Resource | Used for |
| :-- | :-- |
| [**Bruce** firmware](https://github.com/BruceDevices/firmware) · [wiki](https://wiki.bruce.computer/) | Base firmware (AGPL-3.0). Thanks to the BruceDevices team and all contributors, including [@bmorcelli](https://github.com/bmorcelli), [@IncursioHack](https://github.com/IncursioHack), [@Luidiblu](https://github.com/Luidiblu), [@eadmaster](https://github.com/eadmaster), [@rennancockles](https://github.com/rennancockles), [@7h30th3r0n3](https://github.com/7h30th3r0n3), [@Tawank](https://github.com/Tawank) and [@pablonymous](https://github.com/pablonymous). |
| [**LilyGO T-Display-S3**](https://github.com/Xinyuan-LilyGO/T-Display-S3) | Hardware, pinout and board support files |
| [**TI CC1101**](https://www.ti.com/lit/ds/symlink/cc1101.pdf) · [Ebyte E07-M1101D](https://www.ebyte.com/) | Sub-GHz transceiver and module pinout |
| [**Nordic nRF24L01P**](https://www.nordicsemi.com/Products/nRF24-series) · [Ebyte E01-ML01DP5](https://www.cdebyte.com/products/E01-ML01DP5/2) | 2.4 GHz transceiver and module pinout |
| [TFT_eSPI](https://github.com/Bodmer/TFT_eSPI) (Bruce fork) | ST7789 display driver |
| [SmartRC-CC1101-Driver-Lib](https://github.com/bmorcelli/SmartRC-CC1101-Driver-Lib) · [rc-switch](https://github.com/bmorcelli/rc-switch) | CC1101 and 433 MHz codec support |
| [RF24](https://github.com/nrf24/RF24) · [RadioLib](https://github.com/jgromes/RadioLib) | nRF24 and other radio drivers |
| [ESP32_Button](https://github.com/bmorcelli/ESP32_Button) · BruceHAL (bundled in Bruce, `lib/HAL`) | Button handling and hardware abstraction |
| ESP8266Audio, ESPAsyncWebServer, AsyncTCP, FastLED, PNGdec, AnimatedGIF, JPEGDecoder, ArduinoJson, NimBLE-Arduino, TinyGPSPlus, IRremoteESP8266, mquickjs | Feature libraries pinned in `platformio.ini` |
| Community pinout references: [olerast.com](https://olerast.com/en/tools/pinout/cc1101-module-2x4), [E01-ML01DP5](https://olerast.com/en/tools/pinout/ebyte-e01-ml01dp5), [bolukan.nl](https://www.bolukan.nl/?p=293) | Cross-checking CC1101 / E01 module diagrams |
| [PlatformIO](https://platformio.org/) · [pioarduino](https://github.com/pioarduino/platform-espressif32) · [esptool](https://github.com/espressif/esptool) | Build and flashing toolchain |

Full list with links: [`docs/credits.md`](docs/credits.md).

---

## License & disclaimer

This firmware is a derivative of **Bruce** and is distributed under the **GNU Affero General Public License v3.0** — see [`LICENSE`](LICENSE).

Triada is intended for legal, authorized security testing and hardware research only. You are responsible for complying with the laws of your jurisdiction. The authors assume no liability for misuse or damage. Use at your own risk.
