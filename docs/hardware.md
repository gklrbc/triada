# Triada — hardware

Triada is a handheld pentest multitool built on a **LilyGO T-Display S3 (Basic)** module.
Two radios, a microSD card and an IR blaster hang on the module's two 12-pin headers;
three external buttons replace the stock navigation.

```
                 ┌──────────────────────────────┐
   CC1101 ──SPI──┤                              ├──SPI── MicroSD
  (sub-GHz)      │   LilyGO T-Display S3        │
                 │   ESP32-S3 · 16 MB · 8 MB    │
    E01  ──SPI──┤   1.9" ST7789 320×170        ├──GPIO── IR LED / receiver
   (2.4 GHz)     │                              │
                 └──────────────────────────────┘
                    SEL 44   UP 16   DW 43  (to GND)
```

## Bill of materials

| # | Part | Notes |
| :-: | :-- | :-- |
| 1 | LilyGO **T-Display S3 (Basic)** | ESP32-S3, 16 MB flash, 8 MB PSRAM, 1.9″ ST7789 320×170, USB-C. **Basic, not Touch.** |
| 2 | **CC1101** module, 8-pin 2×4 (E07-M1101D style) | 300–928 MHz transceiver, 3.3 V |
| 3 | **Ebyte E01-ML01DP5** | nRF24L01P + PA/LNA, 2.4 GHz, up to 20 dBm |
| 4 | **MicroSD** card socket (SPI) | FAT32, any size up to 32 GB is safe |
| 5 | IR LED(s) + driver transistor | 940 nm, on GPIO17 |
| 6 | IR receiver (optional) | 38 kHz demodulator, on GPIO18 |
| 7 | 3 × tactile buttons | wired to GND, internal pull-ups |
| 8 | 1S Li-ion cell — 18650 (NCR18650B, 3400 mAh) | cell voltage on GPIO4 through the module divider; TP4065 charger on the T-Display S3 |
| 9 | Carrier PCB / perfboard | headers, decoupling, antenna clearance |

> **3.3 V only.** CC1101, E01 and the SD card are not 5 V tolerant. The `5V` pin of
> the module is not used by Triada.

## Shared SPI bus

All three SPI devices share one bus. Only the chip selects differ, so every driver
must deselect the others before talking (Bruce's `SPI` helpers do this).

| Signal | GPIO | Header |
| :-- | :--: | :-- |
| SCK | 12 | top, pin 6 |
| MOSI | 11 | top, pin 7 |
| MISO | 13 | top, pin 5 |

## Device wiring

| Device | VCC | GND | CS / CSN | Extra |
| :-- | :--: | :--: | :--: | :-- |
| CC1101 | 3V3 | GND | GPIO 2 | GDO0 → GPIO 21, GDO2 — n/c |
| E01-ML01DP5 | 3V3 | GND | GPIO 10 | CE → GPIO 3, IRQ — n/c |
| MicroSD | 3V3 | GND | GPIO 1 | — |
| IR blaster | — | GND | — | TX → GPIO 17 |
| IR receiver | 3V3 | GND | — | OUT → GPIO 18 |
| Buttons | — | GND | — | SEL 44 · UP 16 · DW 43 |

Add 100 nF + 10 µF close to the E01 supply pins: the PA pulls current spikes of
several hundred mA during transmission, and a weak 3V3 rail resets the module
mid-packet. Keep the antennas at least a few centimetres apart and away from the
MCU and the SD card.

## Buttons

Buttons short the pin to GND (active LOW); the ESP32 internal pull-ups are enabled
in `interface.cpp`, no external resistors are needed.

| Button | GPIO | Header pin, counted from the 43/44 end | Function |
| :-- | :--: | :--: | :-- |
| SEL | 44 | 4 | select / OK (`BTN_ALIAS "OK"`) |
| UP | 16 | 8 | previous item, hold to leave a menu |
| DW | 43 | 3 | next item |

Counting from the 3V3 end of the bottom header the same pins are 9, 5 and 10.

- **Power off** — hold **UP + DW** for ~3 s in the main menu.
- **Wake up** — press **UP**. GPIO16 is an RTC GPIO, so `powerOff()` arms it as the
  `ext0` wake source. GPIO44 (SEL) and GPIO43 (DW) cannot wake the device.
- **GPIO43 is UART0 TX.** The ROM prints its boot log there on every reset. A passive
  button to GND is harmless, but do not hold **DW** during power-up or flashing.

## Header pinout

**Top header**, counted from the `5V` end:

| # | Silk | Function |
| :-: | :--: | :-- |
| 1 | 5V | 5 V — not used |
| 2 | GND | ground |
| 3 | NC | — |
| 4 | NC | — |
| 5 | 13 | SPI MISO |
| 6 | 12 | SPI SCK |
| 7 | 11 | SPI MOSI |
| 8 | 10 | E01 CSN |
| 9 | 3 | E01 CE |
| 10 | 2 | CC1101 CSN |
| 11 | 1 | MicroSD CS |
| 12 | 3V | 3V3 |

**Bottom header**, counted from the `3V3` end:

| # | Silk | Function |
| :-: | :--: | :-- |
| 1 | 3V | 3V3 |
| 2 | GND | ground |
| 3 | GND | ground |
| 4 | NC | — |
| 5 | 16 | UP button |
| 6 | 21 | CC1101 GDO0 |
| 7 | 17 | IR TX |
| 8 | 18 | IR RX |
| 9 | 44 | SEL button |
| 10 | 43 | DW button |
| 11 | GND | ground |
| 12 | GND | ground |

## Module-internal pins (not on the headers)

| Function | GPIO |
| :-- | :-- |
| LCD parallel bus 8-bit (D0–D7), WR, RD | 39–42, 45–48, 8, 9 |
| LCD CS, DC, RST | 6, 7, 5 |
| LCD backlight | 38 |
| LCD power enable (`PIN_POWER_ON`) | 15 |
| Battery ADC (`ANALOG_BAT_PIN`) | 4 |
| Onboard BOOT / IO14 buttons | 0, 14 |
| Native USB D− / D+ | 19, 20 |
| Flash / PSRAM | 26–37 |

## Not present on Triada

- **W5500 Ethernet** — not fitted; CS is left unassigned (`-1`), the option stays
  configurable in Dev Mode.
- **I2C** — no bus at all: `SDA = SCL = -1`. GPIO43/44 are buttons now.
- **GPS / serial UART** — none, for the same reason.

## Power

- The module's battery divider is on GPIO4 (`ANALOG_BAT_PIN`), `ANALOG_BAT_MULTIPLIER`
  scales the ADC result back to cell voltage.
- The gauge samples once per second, takes the median of nine conversions, maps the
  voltage through an **NCR18650B** discharge curve and smooths the result (see
  [`changes.md`](changes.md#battery-gauge)).
- While USB is plugged, the T-Display S3 power path switches the measured `BAT` rail to
  VBUS (~5 V), so the cell cannot be read during charging; the firmware holds the last
  real reading instead of showing 100 %.
- Deep sleep wakes on **UP** only. Keep that in mind when designing an enclosure: the
  power button is effectively `UP`.

## Pin-map configuration guard

`PINS_CONFIG_ID` in `boards/triada/pins_arduino.h` is written to `/brucePins.conf`.
On boot the saved ID is compared with the compiled one; a mismatch (other board, older
pin map) resets the file to the Triada defaults instead of silently driving pins that
belong to another device. Bump the ID string whenever the pin map changes.

## References

- LilyGO T-Display S3 repository and schematic — <https://github.com/Xinyuan-LilyGO/T-Display-S3>
- TI CC1101 datasheet — <https://www.ti.com/lit/ds/symlink/cc1101.pdf>
- Ebyte E01-ML01DP5 — <https://www.cdebyte.com/products/E01-ML01DP5/2>
- Nordic nRF24L01P product page — <https://www.nordicsemi.com/Products/nRF24-series>
- Module pinout cross-checks — [CC1101 2×4](https://olerast.com/en/tools/pinout/cc1101-module-2x4),
  [E01-ML01DP5](https://olerast.com/en/tools/pinout/ebyte-e01-ml01dp5)
- Full credits — [`credits.md`](credits.md)
