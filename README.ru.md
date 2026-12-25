<p align="center">
  <img src="docs/assets/banner.jpeg" alt="Triada — карманный пентест-мультитул на ESP32-S3" width="100%">
</p>

<p align="center">
  <a href="README.md">English</a> · <a href="README.ru.md"><b>Русский</b></a>
</p>

<p align="center">
  <img src="https://img.shields.io/badge/MCU-ESP32--S3-0F766E?style=flat-square" alt="ESP32-S3">
  <img src="https://img.shields.io/badge/radio-CC1101%20%C2%B7%20nRF24-1D4ED8?style=flat-square" alt="CC1101 · nRF24">
  <img src="https://img.shields.io/badge/platform-PlatformIO-F5822A?style=flat-square&logo=platformio&logoColor=white" alt="PlatformIO">
  <img src="https://img.shields.io/badge/based%20on-Bruce-0EA5E9?style=flat-square" alt="Based on Bruce">
  <img src="https://img.shields.io/badge/license-AGPL--3.0-7C3AED?style=flat-square" alt="License: AGPL-3.0">
</p>

**Triada** — карманный пентест-мультитул на базе модуля **LilyGO T-Display S3 (Basic)**, трансивера **CC1101** (sub-GHz), модуля **Ebyte E01-ML01DP5** (nRF24L01P, 2.4 ГГц), карты MicroSD и ИК-излучателя. Управление — три внешние кнопки вместо штатной навигации.

Прошивка — кастомная сборка [Bruce](https://github.com/BruceDevices/firmware) с отдельной платформой `triada`, переработанным движком анимаций меню, стабильным индикатором заряда и рядом доработок, перечисленных ниже.

---

## Особенности

- **Два радио на одной шине SPI** — CC1101 (sub-GHz) и Ebyte E01 (2.4 ГГц) делят SCK/MOSI/MISO с MicroSD; у каждого устройства свой chip-select и управляющие линии.
- **Три внешние кнопки** — `SEL`, `UP`, `DW`, замыкают на GND (active LOW). Энкодер и встроенные кнопки не нужны.
- **Плавные анимации интерфейса** — скольжение подсветки в списках, построчная прокрутка страниц, карусель подменю и перелистывание страниц главного меню. Кадры собираются в спрайтах в PSRAM и выводятся на экран одним трансфером.
- **Спокойный индикатор батареи** — медианная фильтрация АЦП, кривая разряда NCR18650B (3400 мА·ч), экспоненциальное сглаживание и гистерезис; заряд больше не скачет при каждом нажатии кнопки, а при подключённом USB индикатор держит последнее реальное значение вместо прыжка в 100 %.
- **Deep sleep с пробуждением** — кнопка `UP` висит на GPIO16 (RTC-пин) и будит устройство после `POWER OFF`.
- **Всё остальное из Bruce** — Wi-Fi и BLE инструменты, RF сканирование/запись/спектр/брутфорс, nRF24 MouseJack, ИК, файловый менеджер, JavaScript-интерпретатор, BadUSB и т. д.

---

## Железо

| Компонент | Назначение | Интерфейс |
| :-- | :-- | :-- |
| **LilyGO T-Display S3 (Basic)** | ESP32-S3, 16 МБ flash, 8 МБ PSRAM, 1.9″ ST7789 320×170, USB-C | — |
| **TI CC1101** (E07-M1101D, 8 пинов 2×4) | Sub-GHz трансивер, 433 МГц | SPI + GDO0 |
| **Ebyte E01-ML01DP5** | nRF24L01P + PA/LNA, 2.4 ГГц, 20 дБм | SPI + CE |
| **MicroSD** | Хранилище, скрипты, сохранённые сигналы | SPI |
| **ИК-светодиод + драйвер** / опционально приёмник | ИК-передатчик / обучение | GPIO 17 / 18 |
| **3 тактовые кнопки** | Навигация и выбор, замыкают на GND | GPIO 44 / 16 / 43 |
| **18650 Li-ion аккумулятор** (NCR18650B, 3400 мА·ч) | Питание; зарядка TP4065 на T-Display S3, измерение напряжения на GPIO 4 (делитель ÷2) | — |

> [!IMPORTANT]
> Нужна именно **Basic** (не Touch) версия T-Display S3: на Touch-версии GPIO16/17/18/21 заняты тач-панелью, а GPIO16 здесь — одна из кнопок. CC1101, E01 и карта SD — строго **3.3 В**.

### Подключение

Общая шина SPI:

| Сигнал | GPIO |
| :-- | :--: |
| SCK | 12 |
| MOSI | 11 |
| MISO | 13 |

Подключение устройств:

| Устройство | VCC | GND | CS / CSN | Дополнительно |
| :-- | :--: | :--: | :--: | :-- |
| CC1101 | 3V3 | GND | 2 | GDO0 → 21, GDO2 — не подключён |
| Ebyte E01-ML01DP5 | 3V3 | GND | 10 | CE → 3, IRQ — не подключён |
| MicroSD | 3V3 | GND | 1 | — |
| Драйвер ИК-светодиода | — | GND | — | TX → 17, приёмник (опционально) RX → 18 |
| Кнопки | — | GND | — | SEL → 44, UP → 16, DW → 43 |

### Кнопки

| Кнопка | GPIO | Пин гребёнки от края 43/44 | Назначение |
| :-- | :--: | :--: | :-- |
| SEL | 44 | 4 | Выбор / OK (`BTN_ALIAS "OK"`) |
| UP | 16 | 8 | Предыдущий пункт, удержание — выход из меню |
| DW | 43 | 3 | Следующий пункт |

- Кнопки замыкают на **GND**; используются внутренние подтяжки, внешние резисторы не нужны.
- **Выключение**: удерживать **UP + DW** ~3 секунды в главном меню.
- **Пробуждение**: нажать **UP** (GPIO16 — RTC-пин, настроен как источник `ext0`). `SEL` на GPIO44 будить устройство не умеет.
- **GPIO43 — это UART0 TX**: ROM печатает туда лог загрузки, для пассивной кнопки это безопасно — просто не держи **DW** в момент включения/прошивки.

### Распиновка гребёнок

**Верхняя гребёнка** (счёт от края 5V):

| № | Шелкография | Назначение |
| :--: | :--: | :-- |
| 1 | 5V | 5 В — не используется |
| 2 | GND | Земля |
| 3 | NC | — |
| 4 | NC | — |
| 5 | 13 | SPI MISO (общая) |
| 6 | 12 | SPI SCK (общая) |
| 7 | 11 | SPI MOSI (общая) |
| 8 | 10 | E01 CSN |
| 9 | 3 | E01 CE |
| 10 | 2 | CC1101 CSN |
| 11 | 1 | MicroSD CS |
| 12 | 3V | 3V3 |

**Нижняя гребёнка** (счёт от края 3V3):

| № | Шелкография | Назначение |
| :--: | :--: | :-- |
| 1 | 3V | 3V3 |
| 2 | GND | Земля |
| 3 | GND | Земля |
| 4 | NC | — |
| 5 | 16 | Кнопка UP |
| 6 | 21 | CC1101 GDO0 |
| 7 | 17 | IR TX (светодиоды) |
| 8 | 18 | IR RX (опциональный приёмник) |
| 9 | 44 | Кнопка SEL |
| 10 | 43 | Кнопка DW |
| 11 | GND | Земля |
| 12 | GND | Земля |

**Не подключено / не используется на Triada**

- W5500 Ethernet — не установлен (CS не назначен).
- Шина I2C — отсутствует (`SDA = SCL = -1`).
- GPS / serial UART — отсутствует; GPIO43/44 заняты кнопками.
- Внутренние пины модуля: LCD 5–9 и 38–42, 45–48; подсветка 38; питание панели 15; АЦП батареи 4; встроенные кнопки 0 и 14; USB 19/20; flash/PSRAM 26–37.

Подробнее: [`boards/triada/connections.md`](boards/triada/connections.md) · [`docs/hardware.md`](docs/hardware.md).

<p align="center">
  <img src="docs/assets/cc1101-pinout.png" alt="Распиновка CC1101 — вид сверху и снизу" width="49%">
  <img src="docs/assets/e01-pinout.png" alt="Распиновка Ebyte E01-ML01DP5 — вид сверху и снизу" width="49%">
</p>

---

## Прошивка

### Что добавлено к Bruce

| Область | Что сделано |
| :-- | :-- |
| **Поддержка платы** | Новая платформа `boards/triada`: карта пинов, `interface.cpp`, `triada.ini`. `PINS_CONFIG_ID` сбрасывает `/brucePins.conf` при изменении распиновки. |
| **Анимации меню** | Скольжение подсветки, плавная построчная прокрутка списков, карусель в `MENU_TYPE_SUBMENU`, горизонтальное перелистывание главного меню. Переключатель: `Config → Display & UI → Animations`. |
| **Индикатор батареи** | `getBattery()` опрашивает АЦП раз в секунду, берёт медиану из 9 отсчётов, пересчитывает напряжение по кривой разряда NCR18650B (3400 мА·ч), сглаживает EMA и мёртвой зоной 0.75 %. Пока подключён USB, силовой тракт подаёт на АЦП VBUS (~5 В), поэтому индикатор держит последнее реальное значение ячейки вместо прыжка в 100 %. Виджет батареи очищает всю область перед отрисовкой, добавлены «носик», сегменты и цветовые пороги. |
| **Питание** | `powerOff()` использует кнопку `UP` (GPIO16) как источник пробуждения из deep sleep, RTC-подтяжка включается явно. |
| **Рендеринг** | Сборка кадров меню в спрайтах в PSRAM; redirect-хук в `tft_logger` позволяет рисовать иконки главного меню в спрайты, не ломая лог экрана для WebUI, когда WebUI активен. |

### Сборка и прошивка

Нужны: [PlatformIO](https://platformio.org/) с платформой `pioarduino` ESP32 и USB-кабель с передачей данных.

```bash
# сборка прошивки и объединённого образа (Bruce-triada.bin)
pio run -e triada

# прошивка объединённого образа по смещению 0x0
esptool --chip esp32s3 --port COM6 --baud 921600 write_flash 0x0 Bruce-triada.bin
```

- Сборка создаёт объединённый образ `Bruce-triada.bin` (bootloader + таблица разделов + приложение), готовый к прошивке по адресу `0x0`.
- Если `pio run` завершился успешно, но `firmware.bin` / `Bruce-triada.bin` остались со старым временем изменения — удали `.pio/buildcache` и пересобери: кэш PlatformIO иногда подсовывает старый образ приложения.
- Цель `upload` в PlatformIO может зависать в Windows-консолях с не-UTF-8 кодовой страницей из-за прогресс-бара esptool; прошивка напрямую через `esptool` обходит эту проблему.
- Версии библиотек зафиксированы в `platformio.ini`, чтобы сборка оставалась воспроизводимой на текущем тулчейне.

Подробности и решение проблем — в [`docs/build.md`](docs/build.md).

### Структура проекта

| Путь | Назначение |
| :-- | :-- |
| `boards/triada/pins_arduino.h` | Карта пинов Triada (SPI, радио, SD, ИК, кнопки, дисплей) |
| `boards/triada/interface.cpp` | Кнопки, обработчик ввода, `powerOff()`, `checkReboot()` |
| `boards/triada/triada.ini` | Окружение PlatformIO `[env:triada]` |
| `boards/triada/connections.md` | Схема подключения и распиновка |
| `src/core/display.cpp` | Анимации меню, сборка спрайтов, виджет батареи |
| `src/core/utils.cpp` | Опрос и фильтрация батареи |
| `src/core/main_menu.cpp`, `src/core/main_menu.h` | Анимация перелистывания главного меню |
| `include/MenuItemInterface.h` | Хелпер `syncRotation()` для композитора страниц |
| `include/tftLogger.h`, `src/core/tftLogger/tftLogger.cpp` | Redirect-хук для off-screen рендеринга |
| `src/core/config.h`, `config.cpp`, `configPins.cpp`, `menu_items/ConfigMenu.cpp` | Опция `uiAnimations` и ID конфигурации пинов |
| `docs/` | Сборка, железо, ресурсы, изменения, ассеты README |

Полный список изменений относительно upstream Bruce — в [`docs/changes.md`](docs/changes.md).

---

## Ресурсы и благодарности

Без этих проектов и людей Triada бы не было.

| Ресурс | Где использован |
| :-- | :-- |
| [**Bruce** firmware](https://github.com/BruceDevices/firmware) · [wiki](https://wiki.bruce.computer/) | Базовая прошивка (AGPL-3.0). Спасибо команде BruceDevices и всем контрибьюторам, включая [@bmorcelli](https://github.com/bmorcelli), [@IncursioHack](https://github.com/IncursioHack), [@Luidiblu](https://github.com/Luidiblu), [@eadmaster](https://github.com/eadmaster), [@rennancockles](https://github.com/rennancockles), [@7h30th3r0n3](https://github.com/7h30th3r0n3), [@Tawank](https://github.com/Tawank) и [@pablonymous](https://github.com/pablonymous). |
| [**LilyGO T-Display-S3**](https://github.com/Xinyuan-LilyGO/T-Display-S3) | Железо, распиновка и board-файлы |
| [**TI CC1101**](https://www.ti.com/lit/ds/symlink/cc1101.pdf) · [Ebyte E07-M1101D](https://www.ebyte.com/) | Sub-GHz трансивер и распиновка модуля |
| [**Nordic nRF24L01P**](https://www.nordicsemi.com/Products/nRF24-series) · [Ebyte E01-ML01DP5](https://www.cdebyte.com/products/E01-ML01DP5/2) | Трансивер 2.4 ГГц и распиновка модуля |
| [TFT_eSPI](https://github.com/Bodmer/TFT_eSPI) (форк в Bruce) | Драйвер дисплея ST7789 |
| [SmartRC-CC1101-Driver-Lib](https://github.com/bmorcelli/SmartRC-CC1101-Driver-Lib) · [rc-switch](https://github.com/bmorcelli/rc-switch) | Поддержка CC1101 и кодов 433 МГц |
| [RF24](https://github.com/nrf24/RF24) · [RadioLib](https://github.com/jgromes/RadioLib) | Драйверы nRF24 и других радио |
| [ESP32_Button](https://github.com/bmorcelli/ESP32_Button) · BruceHAL (в составе Bruce, `lib/HAL`) | Работа с кнопками и аппаратная абстракция |
| ESP8266Audio, ESPAsyncWebServer, AsyncTCP, FastLED, PNGdec, AnimatedGIF, JPEGDecoder, ArduinoJson, NimBLE-Arduino, TinyGPSPlus, IRremoteESP8266, mquickjs | Библиотеки, зафиксированные в `platformio.ini` |
| Справочники по распиновке: [olerast.com](https://olerast.com/en/tools/pinout/cc1101-module-2x4), [E01-ML01DP5](https://olerast.com/en/tools/pinout/ebyte-e01-ml01dp5), [bolukan.nl](https://www.bolukan.nl/?p=293) | Сверка распиновки модулей CC1101 / E01 |
| [PlatformIO](https://platformio.org/) · [pioarduino](https://github.com/pioarduino/platform-espressif32) · [esptool](https://github.com/espressif/esptool) | Сборка и прошивка |

Полный список со ссылками — в [`docs/credits.md`](docs/credits.md).

---

## Лицензия и дисклеймер

Прошивка является производной от **Bruce** и распространяется под **GNU Affero General Public License v3.0** — см. [`LICENSE`](LICENSE).

Triada предназначена только для легального тестирования безопасности на собственных или авторизованных устройствах и для аппаратных исследований. Ответственность за соблюдение законодательства вашей юрисдикции лежит на пользователе. Авторы не несут ответственности за неправомерное использование или повреждения. Используйте на свой риск.
