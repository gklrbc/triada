#ifndef Pins_Arduino_h
#define Pins_Arduino_h

#include "soc/soc_caps.h"
#include <stdint.h>

// Triada: LilyGO T-Display S3 module on the Triada carrier board.
// Radios, MicroSD and IR follow the stock Bruce connections.md layout for the
// T-Display S3 custom SPI board; three external buttons are wired to free pins.
// Full pin map: boards/triada/connections.md
#ifndef DEVICE_NAME
#define DEVICE_NAME "Triada"
#endif

// Bump this whenever the Triada pin map changes: a /brucePins.conf saved by an
// older pinout (or another board) is then reset to these defaults on boot.
#define PINS_CONFIG_ID "Triada-TDS3-stock-r2"

// Shared SPI bus: CC1101, Ebyte E01 (nRF24) and MicroSD
#define SPI_SS_PIN 10
#define SPI_MOSI_PIN 11
#define SPI_MISO_PIN 13
#define SPI_SCK_PIN 12

static const uint8_t SS = SPI_SS_PIN;
static const uint8_t MOSI = SPI_MOSI_PIN;
static const uint8_t MISO = SPI_MISO_PIN;
static const uint8_t SCK = SPI_SCK_PIN;

// No I2C bus / GPS UART on Triada: GPIO43/44 are used for buttons. These
// symbols only satisfy the Arduino Wire library defaults; -1 keeps
// Wire.begin() from driving any pin.
static const int8_t SDA = -1;
static const int8_t SCL = -1;

// MicroSD module
#define SDCARD_CS 1
#define SDCARD_SCK SPI_SCK_PIN
#define SDCARD_MISO SPI_MISO_PIN
#define SDCARD_MOSI SPI_MOSI_PIN

// CC1101 (Sub-GHz)
#define USE_CC1101_VIA_SPI
#define CC1101_SS_PIN 2
#define CC1101_GDO0_PIN 21
#define CC1101_MOSI_PIN SPI_MOSI_PIN
#define CC1101_SCK_PIN SPI_SCK_PIN
#define CC1101_MISO_PIN SPI_MISO_PIN

// Ebyte E01 (nRF24-compatible 2.4 GHz)
#define USE_NRF24_VIA_SPI
#define NRF24_SS_PIN 10 // E01 CSN
#define NRF24_CE_PIN 3  // E01 CE
#define NRF24_MOSI_PIN SPI_MOSI_PIN
#define NRF24_SCK_PIN SPI_SCK_PIN
#define NRF24_MISO_PIN SPI_MISO_PIN

// W5500 is not fitted on Triada; its CS stays unassigned so the option can be configured in Dev Mode
#define USE_W5500_VIA_SPI
#define W5500_SS_PIN -1
#define W5500_MOSI_PIN SPI_MOSI_PIN
#define W5500_SCK_PIN SPI_SCK_PIN
#define W5500_MISO_PIN SPI_MISO_PIN
#define W5500_INT_PIN -1

// IR blaster (LEDs through a driver on GPIO17) / optional IR receiver on GPIO18
#define TXLED 17
#define RXLED 18

// Control buttons: three external buttons to GND (active LOW).
// GPIO44 = LilyGO header pin 3, GPIO16 = pin 8, GPIO43 = pin 4.
// UP sits on GPIO16 because it is an RTC GPIO (needed for deep-sleep wakeup).
#define BTN_ALIAS "\"OK\""
#define HAS_3_BUTTONS
#define UP_BTN 16
#define SEL_BTN 44
#define DW_BTN 43
#define BTN_ACT LOW

// TFT_eSPI display (parallel 8-bit ST7789, same panel as the stock T-Display S3)
#define USER_SETUP_LOADED
#define ST7789_DRIVER 1
#define TFT_BACKLIGHT_ON 1
#define INIT_SEQUENCE_3
#define CGRAM_OFFSET
#define TFT_RGB_ORDER TFT_RGB
#define TFT_INVERSION_ON
#define TFT_PARALLEL_8_BIT
#define SMOOTH_FONT 1
#define TFT_WIDTH 170
#define TFT_HEIGHT 320
#define TFT_BL 38
#define TFT_CS 6
#define TFT_DC 7
#define TFT_RST 5
#define TFT_D0 39
#define TFT_D1 40
#define TFT_D2 41
#define TFT_D3 42
#define TFT_D4 45
#define TFT_D5 46
#define TFT_D6 47
#define TFT_D7 48
#define TFT_WR 8
#define TFT_RD 9

#define SPI_FREQUENCY 40000000
#define SPI_READ_FREQUENCY 20000000

// Display setup
#define HAS_SCREEN
#define ROTATION 3
#define MINBRIGHT (uint8_t)1

// Font sizes
#define FP 1
#define FM 2
#define FG 3

// Battery / power (T-Display S3 module)
#define PIN_POWER_ON 15
#define ANALOG_BAT_PIN 4
// Triada runs on a single 18650 cell (NCR18650B, 3400 mAh): flat plateau
// around 3.6-3.8 V, so use its discharge curve instead of the LiPo one.
#define BATTERY_18650B 1

// IR pin polarity (generic)
#define LED_ON HIGH
#define LED_OFF LOW

// BadUSB
#define USB_as_HID 1

#endif /* Pins_Arduino_h */
