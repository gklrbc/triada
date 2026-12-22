# Triada pinout (LilyGO T-Display S3 module)

Radios, MicroSD and IR follow the stock Bruce `connections.md` layout for the
T-Display S3 custom SPI board. The EC11 encoder was dropped; GPIO16, GPIO43 and
GPIO44 are used for three external buttons.

## Buttons (external, to GND, active LOW)

Bottom header, counting from the 3V3 end: 3V, GND, GND, NC, 16, 21, 17,
18, 44, 43, GND, GND (so 16 is pin 8 counting from the 43/44 end).

| Button | GPIO | LilyGO header pin (from 43/44 end) |
| :----- | :--: | :--------------------------------: |
| SEL    | 44   | 3                                  |
| UP     | 16   | 8                                  |
| DW     | 43   | 4                                  |

UP is on GPIO16 because it is an RTC GPIO: it is used for deep-sleep wakeup
(`powerOff()` -> `esp_sleep_enable_ext0_wakeup`). SEL on GPIO44 is not an RTC
GPIO and cannot wake the device from deep sleep.

## Shared SPI bus (CC1101 / E01 / MicroSD)

| Signal | GPIO |
| :----- | :--: |
| MOSI   | 11   |
| MISO   | 13   |
| SCK    | 12   |

## Chip selects, control and IR lines

| Device   | Signal | GPIO |
| :------- | :----- | :--: |
| MicroSD  | CS     | 1    |
| CC1101   | CSN    | 2    |
| CC1101   | GDO0   | 21   |
| E01      | CSN    | 10   |
| E01      | CE     | 3    |
| IR       | TX (blaster LEDs) | 17 |
| IR       | RX (optional receiver) | 18 |

## Not assigned

- I2C (`GROVE_SDA/SCL`), GPS/serial UART (`SERIAL_TX/RX`, `GPS_SERIAL_*`): none.
  GPIO43/44 are buttons now, so there is no I2C bus and no GPS UART on Triada.
- W5500: not fitted (CS unassigned).

## Module-internal (LilyGO T-Display S3, not on the headers)

| Function | GPIO |
| :------- | :--: |
| LCD parallel bus + backlight | 5-9, 38-42, 45-48 |
| LCD power enable (`PIN_POWER_ON`) | 15 |
| Battery ADC (`ANALOG_BAT_PIN`) | 4 |
| Onboard BOOT button | 0 |
| Onboard IO14 button | 14 |
| Native USB | 19, 20 |
| Flash / PSRAM | 26-37 |

## Notes

- The onboard BOOT button (GPIO0) is kept free so the module can still be put into
  download mode; pressing it during reset enters flashing mode.
- GPIO43 is the ROM UART0 TX pin: the bootloader prints its log there on every
  reset. With a passive button to GND on that pin this is harmless; just do not
  hold UP during power-up (the ROM would drive the line into the pressed button).
- `PINS_CONFIG_ID` in `pins_arduino.h` is stored in `/brucePins.conf` as the
  `board` field. Bump it whenever this pin map changes so old saved pins are
  discarded automatically on the next boot.
