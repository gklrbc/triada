# Credits & resources

Triada is a fork of **Bruce** and stands on the shoulders of a lot of open work.
This page lists everything the project uses or references, with links.

## Upstream firmware

| Project | License | What Triada takes from it |
| :-- | :-- | :-- |
| [**Bruce** — `BruceDevices/firmware`](https://github.com/BruceDevices/firmware) | AGPL-3.0 | The entire firmware: menus, apps, radio tools, WebUI, filesystem layout, build system. |
| [Bruce wiki](https://wiki.bruce.computer/) | — | Usage documentation for the inherited features. |

Thanks to the Bruce team and its contributors, including
[@bmorcelli](https://github.com/bmorcelli),
[@IncursioHack](https://github.com/IncursioHack),
[@Luidiblu](https://github.com/Luidiblu),
[@eadmaster](https://github.com/eadmaster),
[@rennancockles](https://github.com/rennancockles),
[@7h30th3r0n3](https://github.com/7h30th3r0n3),
[@Tawank](https://github.com/Tawank),
[@pablonymous](https://github.com/pablonymous),
[@Smoochiee](https://github.com/Smoochiee) and
[TH3_KR4K3N](https://github.com/TH3KR4K3N).

## Hardware documentation

| Resource | Used for |
| :-- | :-- |
| [LilyGO T-Display-S3](https://github.com/Xinyuan-LilyGO/T-Display-S3) | Board schematic, header pinout, display and power pins |
| [TI CC1101 datasheet](https://www.ti.com/lit/ds/symlink/cc1101.pdf) | Transceiver registers, GDO lines, SPI timing |
| [Ebyte E07-M1101D](https://www.ebyte.com/) | CC1101 module footprint and pin order |
| [Nordic nRF24L01P](https://www.nordicsemi.com/Products/nRF24-series) | 2.4 GHz transceiver, CE/CSN/IRQ behaviour |
| [Ebyte E01-ML01DP5](https://www.cdebyte.com/products/E01-ML01DP5/2) | nRF24 module pinout and PA/LNA supply notes |
| [olerast.com — CC1101 2×4 module](https://olerast.com/en/tools/pinout/cc1101-module-2x4) | Cross-check of the CC1101 module pin order |
| [olerast.com — E01-ML01DP5](https://olerast.com/en/tools/pinout/ebyte-e01-ml01dp5) | Cross-check of the E01 module pin order |
| [bolukan.nl — nRF24L01+ modules](https://www.bolukan.nl/?p=293) | Second reference for nRF24 module variants |
| `Docs/LILYGO-T-DISPLAY-S3_4.jpg` (in the project workspace) | Header silkscreen photo used to verify the 43/44-end pin numbering |

## Libraries pinned in `platformio.ini`

| Library | Author / fork | Used for |
| :-- | :-- | :-- |
| [TFT_eSPI](https://github.com/Bodmer/TFT_eSPI) (Bruce fork, 2.5.43) | Bodmer | ST7789 parallel display driver, sprites |
| [TFT_eSPI_QRcode](https://github.com/dsilletti/TFT_eSPI_QRcode) | dsilletti | QR codes on screen |
| [SmartRC-CC1101-Driver-Lib](https://github.com/bmorcelli/SmartRC-CC1101-Driver-Lib) | bmorcelli fork | CC1101 driver |
| [rc-switch](https://github.com/bmorcelli/rc-switch) | bmorcelli fork | 433 MHz codec |
| [RF24](https://github.com/nrf24/RF24) | nrf24 | nRF24 / E01 driver |
| [RadioLib](https://github.com/jgromes/RadioLib) (7.7.0) | Jan Gromeš | Additional radio drivers |
| [NimBLE-Arduino](https://github.com/h2zero/NimBLE-Arduino) | h2zero | BLE stack |
| [ESP32_Button](https://github.com/bmorcelli/ESP32_Button) | bmorcelli | Button handling |
| BruceHAL (bundled in Bruce, `lib/HAL`) | BruceDevices | Hardware abstraction |
| [IRremoteESP8266](https://github.com/bmorcelli/IRremoteESP8266) | bmorcelli fork | IR protocols |
| [ESPAsyncWebServer](https://github.com/ESP32Async/ESPAsyncWebServer) (3.11.0) · [AsyncTCP](https://github.com/ESP32Async/AsyncTCP) (3.4.10) | ESP32Async | WebUI |
| [ArduinoJson](https://github.com/bblanchon/ArduinoJson) | Benoît Blanchon | Config and data files |
| [FastLED](https://github.com/FastLED/FastLED) (3.10.3) | FastLED | Addressable LEDs |
| [ESP8266Audio](https://github.com/earlephilhower/ESP8266Audio) (2.4.1) · [ESP8266SAM](https://github.com/earlephilhower/ESP8266SAM) | Earle Philhower | Audio playback / speech |
| [PNGdec](https://github.com/bitbank2/PNGdec) · [AnimatedGIF](https://github.com/bitbank2/AnimatedGIF) · [JPEGDecoder](https://github.com/bitbank2/JPEGDecoder) | Larry Bank | Image and GIF decoding |
| [TinyGPSPlus](https://github.com/mikalhart/TinyGPSPlus) | Mikal Hart | GPS parsing |
| [mquickjs](https://github.com/BruceDevices/mquickjs) | BruceDevices fork | JavaScript interpreter |
| [Arduino_MFRC522v2](https://github.com/rennancockles/Arduino_MFRC522v2) · [Adafruit PN532](https://github.com/emericklaw/Adafruit-PN532_Bruce) | rennancockles, emericklaw | NFC/RFID readers |
| [ESP32-PsRamFS](https://github.com/bmorcelli/ESP32-PsRamFS) | bmorcelli | PSRAM filesystem |
| [WireGuard-ESP32-Arduino](https://github.com/sayacom/WireGuard-ESP32-Arduino) · [LibSSH-ESP32](https://github.com/ewpa/LibSSH-ESP32) | sayacom, ewpa | VPN / SSH tools inherited from Bruce |

The full list, with exact versions and URLs, is in [`platformio.ini`](../platformio.ini).

## Toolchain

| Tool | Used for |
| :-- | :-- |
| [PlatformIO Core](https://platformio.org/) | Build system |
| [pioarduino platform-espressif32](https://github.com/pioarduino/platform-espressif32) 55.03.36 | Arduino 3.3.6 / ESP-IDF toolchain |
| [esptool](https://github.com/espressif/esptool) | Merged image generation and flashing |
| [Pillow](https://python-pillow.org/) | Rendering `docs/assets/banner.png` |

## Fonts in README assets

The banner and pinout drawings use Windows system fonts (Segoe UI, Segoe UI Semibold,
Consolas) for rendering only; no font files are redistributed in this repository.

## Triada-specific work

Everything listed in [`changes.md`](changes.md) — the `triada` board target, the menu
animation engine, the battery gauge rework, the deep-sleep wake-up and the
documentation — was written for this project.
