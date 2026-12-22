# Building and flashing Triada

## Requirements

| Tool | Version used | Notes |
| :-- | :-- | :-- |
| [PlatformIO Core](https://platformio.org/) | 6.x | `pio` on `PATH`, or `~/.platformio/penv/Scripts/pio.exe` on Windows |
| ESP32 platform | `pioarduino` fork, pinned in `platformio.ini` | installed automatically on the first build |
| [esptool](https://github.com/espressif/esptool) | ships with PlatformIO | used for the merged image |
| Python | 3.9+ | UTF-8 mode recommended on Windows |
| USB-C **data** cable | — | charge-only cables are the usual cause of "no port" |

The default environment is `triada` (`default_envs` in `platformio.ini`), so plain
`pio run` builds Triada.

## Build

```bash
pio run -e triada
```

Output:

| File | Purpose |
| :-- | :-- |
| `.pio/build/triada/firmware.bin` | application only |
| `.pio/build/triada/bootloader.bin`, `partitions.bin` | boot chain |
| `Bruce-triada.bin` | merged image: bootloader + partition table + app, flash at `0x0` |

The merged image is produced by `build.py` (a post-action on `firmware.bin`), which
calls `esptool merge-bin` with the ESP32-S3 bootloader offset `0x0`, the partition
table at `0x8000` and the application at `0x10000`. `custom_16Mb.csv` is the
partition table (16 MB flash).

On Windows, if the console code page is not UTF-8, set it for the build shell:

```powershell
$env:PYTHONUTF8 = 1
$env:PYTHONIOENCODING = "utf-8"
& "$HOME\.platformio\penv\Scripts\pio.exe" run -e triada
```

## Flash

The board must appear as a COM port (Windows) or `/dev/ttyACM*` (Linux/macOS).
ESP32-S3 exposes native USB, so no CH340/CP210x driver is needed.

```bash
esptool --chip esp32s3 --port COM6 --baud 921600 \
        --before default_reset --after hard_reset \
        write_flash 0x0 Bruce-triada.bin
```

- `0x0` is correct for the **merged** image. Flashing `firmware.bin` alone must go to
  the application offset from the partition table.
- If the port does not open, hold **BOOT** (GPIO0), tap **RST**, release **BOOT**, then
  flash; `--after hard_reset` brings the firmware up afterwards.
- Verify the result: esptool prints `Hash of data verified.` at the end.

## Troubleshooting

| Symptom | Cause / fix |
| :-- | :-- |
| `pio run` succeeds but `firmware.bin` keeps an old timestamp | PlatformIO restored a stale image from `.pio/buildcache`. Delete `.pio/buildcache` and rebuild. |
| `pio run -t upload` hangs on Windows | esptool's progress bar breaks on non-UTF-8 code pages. Flash the merged image with `esptool` directly, as above. |
| Port disappears mid-flash | Weak cable or a power-hungry radio module. Use a powered hub / short cable; flashing draws less current, so this is usually cabling. |
| Device boots but pins look wrong | `/brucePins.conf` from another board or an older pin map. `PINS_CONFIG_ID` mismatch resets it automatically; otherwise delete the file from the SD card or LittleFS. |
| Screen stays black after flashing a new pin map | `PIN_POWER_ON` (GPIO15) and backlight (GPIO38) are handled by the board file — make sure the `triada` environment was actually built, not another `default_envs` entry. |
| No battery percentage | `ANALOG_BAT_PIN` (GPIO4) unconnected, or `ANALOG_BAT_MULTIPLIER` not matching the module divider. |

## Runtime switches

| Setting | Where | Effect |
| :-- | :-- | :-- |
| Animations | `Config → Display & UI → Animations` | `bruceConfig.uiAnimations`, stored in `/bruce.conf`, default ON |
| Rotation | `Config → Display & UI → Orientation` | 0–3, animation paths follow the rotation |
| Brightness | `Config → Display & UI → Brightness` | — |
| UI theme / colour | `Config → Display & UI → UI Theme / UI Color` | image and GIF icons skip the sprite animations |

## Working on the board target

- Board files live in `boards/triada/` and are compiled in through
  `build_src_filter = ${env.build_src_filter} +<../boards/triada>`.
- `pins_arduino.h` is the single source of truth for the pin map; it also feeds
  `TFT_eSPI` (`USER_SETUP_LOADED`), so the display setup is not edited in a library.
- `interface.cpp` provides `InputHandler`, the button mapping and `powerOff()`.
- After changing the pin map, bump `PINS_CONFIG_ID` so existing devices discard the
  saved configuration.
- Library versions in `platformio.ini` are pinned on purpose: the animation and
  display code is written against the current TFT_eSPI fork and RadioLib 7.7.0.
