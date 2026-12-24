/*
 * nrf_diag.cpp - NRF24 / E01 SPI diagnostic
 *
 * Reads the nRF24 register bank directly (bypassing the RF24 library) at
 * 10 MHz, 4 MHz and 1 MHz, runs a write/read-back test on TX_ADDR, then
 * repeats the read with a bit-banged SPI to tell a peripheral/speed problem
 * from a wiring/chip problem, and finally checks the lines for shorts using
 * the internal pull-ups / pull-downs.
 *
 * Results are shown on screen and printed to Serial.
 */

#include "nrf_common.h"
#include "../../core/display.h"
#include <SPI.h>
#include <string.h>

static const uint8_t NRF_DIAG_WR[5] = {0xA5, 0x5A, 0xC3, 0x3C, 0x96};

/* ---------------- hardware SPI helpers (nRF24 command set) ---------------- */

static uint8_t nrfDiagRead(SPIClass &spi, uint8_t reg) {
    digitalWrite(bruceConfigPins.NRF24_bus.cs, LOW);
    delayMicroseconds(5);
    spi.transfer(reg & 0x1F);
    uint8_t v = spi.transfer(0x00);
    digitalWrite(bruceConfigPins.NRF24_bus.cs, HIGH);
    delayMicroseconds(5);
    return v;
}

static void nrfDiagReadBuf(SPIClass &spi, uint8_t reg, uint8_t *buf, size_t len) {
    digitalWrite(bruceConfigPins.NRF24_bus.cs, LOW);
    delayMicroseconds(5);
    spi.transfer(reg & 0x1F);
    for (size_t i = 0; i < len; i++) { buf[i] = spi.transfer(0x00); }
    digitalWrite(bruceConfigPins.NRF24_bus.cs, HIGH);
    delayMicroseconds(5);
}

static void nrfDiagWriteBuf(SPIClass &spi, uint8_t reg, const uint8_t *buf, size_t len) {
    digitalWrite(bruceConfigPins.NRF24_bus.cs, LOW);
    delayMicroseconds(5);
    spi.transfer(reg | 0x20);
    for (size_t i = 0; i < len; i++) { spi.transfer(buf[i]); }
    digitalWrite(bruceConfigPins.NRF24_bus.cs, HIGH);
    delayMicroseconds(5);
}

/* ---------------- bit-banged SPI helpers (mode 0) ---------------- */

static uint8_t nrfBbXfer(uint8_t out) {
    uint8_t in = 0;
    for (int8_t i = 7; i >= 0; i--) {
        digitalWrite(bruceConfigPins.NRF24_bus.mosi, (out >> i) & 1);
        delayMicroseconds(3);
        digitalWrite(bruceConfigPins.NRF24_bus.sck, HIGH);
        delayMicroseconds(3);
        in = (uint8_t)((in << 1) | (digitalRead(bruceConfigPins.NRF24_bus.miso) ? 1 : 0));
        digitalWrite(bruceConfigPins.NRF24_bus.sck, LOW);
        delayMicroseconds(3);
    }
    return in;
}

static uint8_t nrfBbRead(uint8_t reg) {
    digitalWrite(bruceConfigPins.NRF24_bus.cs, LOW);
    delayMicroseconds(5);
    nrfBbXfer(reg & 0x1F);
    uint8_t v = nrfBbXfer(0x00);
    digitalWrite(bruceConfigPins.NRF24_bus.cs, HIGH);
    delayMicroseconds(5);
    return v;
}

static void nrfBbReadBuf(uint8_t reg, uint8_t *buf, size_t len) {
    digitalWrite(bruceConfigPins.NRF24_bus.cs, LOW);
    delayMicroseconds(5);
    nrfBbXfer(reg & 0x1F);
    for (size_t i = 0; i < len; i++) { buf[i] = nrfBbXfer(0x00); }
    digitalWrite(bruceConfigPins.NRF24_bus.cs, HIGH);
    delayMicroseconds(5);
}

static void nrfBbWriteBuf(uint8_t reg, const uint8_t *buf, size_t len) {
    digitalWrite(bruceConfigPins.NRF24_bus.cs, LOW);
    delayMicroseconds(5);
    nrfBbXfer(reg | 0x20);
    for (size_t i = 0; i < len; i++) { nrfBbXfer(buf[i]); }
    digitalWrite(bruceConfigPins.NRF24_bus.cs, HIGH);
    delayMicroseconds(5);
}

/* ---------------- diagnostic entry ---------------- */

void nrf_diag() {
    const int sck = (int)bruceConfigPins.NRF24_bus.sck;
    const int miso = (int)bruceConfigPins.NRF24_bus.miso;
    const int mosi = (int)bruceConfigPins.NRF24_bus.mosi;
    const int cs = (int)bruceConfigPins.NRF24_bus.cs;
    const int ce = (int)bruceConfigPins.NRF24_bus.io0;
    const int sd_cs = (int)bruceConfigPins.SDCARD_bus.cs;

    pinMode(cs, OUTPUT);
    digitalWrite(cs, HIGH);
    pinMode(ce, OUTPUT);
    digitalWrite(ce, LOW);
    /* Deselect the other slaves on the shared SPI bus (CC1101, microSD).
     * Without this a floating CC1101 CSN keeps the CC1101 selected and it
     * drives MISO low, which looks exactly like a dead nRF24. */
    const int cc_cs = (int)bruceConfigPins.CC1101_bus.cs;
    if (cc_cs != (int)GPIO_NUM_NC) {
        pinMode(cc_cs, OUTPUT);
        digitalWrite(cc_cs, HIGH);
    }
    if (sd_cs != (int)GPIO_NUM_NC && sd_cs != cc_cs && sd_cs != cs) {
        pinMode(sd_cs, OUTPUT);
        digitalWrite(sd_cs, HIGH);
    }
    delay(5);

    drawMainBorder(true);
    tft.setTextSize(FP);
    tft.setTextColor(TFT_WHITE, bruceConfig.bgColor);
    tft.setCursor(6, 30);

    char line[80];
    padprintln(String("NRF24 SPI diag"));
    snprintf(line, sizeof(line), "SCK=%d MISO=%d MOSI=%d CS=%d CE=%d", sck, miso, mosi, cs, ce);
    padprintln(String(line));
    Serial.println("=== NRF24 diagnostic ===");
    Serial.println(line);

    sdcardSPI.begin((int8_t)sck, (int8_t)miso, (int8_t)mosi, (int8_t)sd_cs);
    delay(10);

    bool anyOk = false;
    uint8_t cfg10 = 0, sta10 = 0;
    const uint32_t speeds[3] = {10000000, 4000000, 1000000};

    for (uint8_t s = 0; s < 3; s++) {
        sdcardSPI.beginTransaction(SPISettings(speeds[s], MSBFIRST, SPI_MODE0));
        uint8_t cfg = nrfDiagRead(sdcardSPI, 0x00);  // CONFIG
        uint8_t sta = nrfDiagRead(sdcardSPI, 0x07);  // STATUS
        uint8_t aw = nrfDiagRead(sdcardSPI, 0x03);   // SETUP_AW
        uint8_t fifo = nrfDiagRead(sdcardSPI, 0x17); // FIFO_STATUS
        uint8_t rd[5] = {0, 0, 0, 0, 0};
        nrfDiagWriteBuf(sdcardSPI, 0x10, NRF_DIAG_WR, 5); // TX_ADDR
        nrfDiagReadBuf(sdcardSPI, 0x10, rd, 5);
        sdcardSPI.endTransaction();

        bool ok = memcmp(NRF_DIAG_WR, rd, 5) == 0;
        anyOk |= ok;
        if (s == 0) {
            cfg10 = cfg;
            sta10 = sta;
        }
        snprintf(
            line,
            sizeof(line),
            "%2luM CFG=%02X STA=%02X AW=%02X F=%02X W=%s",
            (unsigned long)(speeds[s] / 1000000),
            cfg,
            sta,
            aw,
            fifo,
            ok ? "OK" : "no"
        );
        padprintln(String(line));
        Serial.println(line);
        delay(5);
    }

    /* Sanity read of the CC1101 on the same bus (VERSION status register 0x31,
     * read-burst header 0xF1). CC1101 answers 0x14 (CC1100: 0x04). */
    uint8_t ccVer = 0;
    if (cc_cs != (int)GPIO_NUM_NC) {
        sdcardSPI.beginTransaction(SPISettings(2000000, MSBFIRST, SPI_MODE0));
        digitalWrite(cc_cs, LOW);
        delayMicroseconds(5);
        sdcardSPI.transfer((uint8_t)(0x31 | 0xC0));
        ccVer = sdcardSPI.transfer(0x00);
        digitalWrite(cc_cs, HIGH);
        sdcardSPI.endTransaction();
        snprintf(line, sizeof(line), "CC1101 CC=%d VERSION=%02X (expect 14)", cc_cs, ccVer);
        padprintln(String(line));
        Serial.println(line);
        delay(5);
    }

    /* ---- bit-banged SPI: detach the hardware SPI peripheral first ---- */
    sdcardSPI.end();
    pinMode(sck, OUTPUT);
    pinMode(mosi, OUTPUT);
    pinMode(miso, INPUT);
    pinMode(cs, OUTPUT);
    pinMode(ce, OUTPUT);
    digitalWrite(sck, LOW);
    digitalWrite(mosi, LOW);
    digitalWrite(cs, HIGH);
    digitalWrite(ce, LOW);
    delayMicroseconds(50);

    uint8_t bbCfg = nrfBbRead(0x00);
    uint8_t bbSta = nrfBbRead(0x07);
    uint8_t bbAw = nrfBbRead(0x03);
    uint8_t bbFifo = nrfBbRead(0x17);
    uint8_t bbRd[5] = {0, 0, 0, 0, 0};
    nrfBbWriteBuf(0x10, NRF_DIAG_WR, 5);
    nrfBbReadBuf(0x10, bbRd, 5);
    bool bbOk = memcmp(NRF_DIAG_WR, bbRd, 5) == 0;
    anyOk |= bbOk;
    snprintf(
        line,
        sizeof(line),
        "BB   CFG=%02X STA=%02X AW=%02X F=%02X W=%s",
        bbCfg,
        bbSta,
        bbAw,
        bbFifo,
        bbOk ? "OK" : "no"
    );
    padprintln(String(line));
    Serial.println(line);

    /* ---- line check: pull-up must read 1, pull-down must read 0 ---- */
    const int pins[5] = {cs, ce, sck, mosi, miso};
    char up[6], dn[6];
    for (int i = 0; i < 5; i++) {
        pinMode(pins[i], INPUT_PULLUP);
        delayMicroseconds(80);
        up[i] = digitalRead(pins[i]) ? '1' : '0';
        pinMode(pins[i], INPUT_PULLDOWN);
        delayMicroseconds(80);
        dn[i] = digitalRead(pins[i]) ? '1' : '0';
        delayMicroseconds(20);
    }
    up[5] = 0;
    dn[5] = 0;
    snprintf(line, sizeof(line), "Lines CS CE SCK MO MI  up=%s dn=%s", up, dn);
    padprintln(String(line));
    Serial.println(line);

    /* ---- restore the shared SPI bus ---- */
    pinMode(cs, OUTPUT);
    digitalWrite(cs, HIGH);
    pinMode(ce, OUTPUT);
    digitalWrite(ce, LOW);
    sdcardSPI.begin((int8_t)sck, (int8_t)miso, (int8_t)mosi, (int8_t)sd_cs);

    const char *verdict;
    if (anyOk) {
        verdict = "CHIP RESPONDS - bus/wiring OK";
    } else if (cfg10 == 0xFF && sta10 == 0xFF) {
        verdict = "MISO=FF: no drive (VCC/GND/CSN/chip?)";
    } else if (cfg10 == 0x00 && sta10 == 0x00) {
        verdict = "MISO=00: check VCC/GND/CSN/MISO";
    } else {
        verdict = "Garbage: check SCK/MOSI/CSN/GND";
    }
    padprintln(String(verdict));
    Serial.println(verdict);
    padprintln(String("Any key to exit"));

    /* The key press that opened this menu is often still held / still queued as
     * AnyKeyPress, which made the screen close at once. Let the finger leave the
     * button, drop the stale events, then wait for a fresh press. */
    delay(400);
    AnyKeyPress = false;
    SelPress = false;
    EscPress = false;
    NextPress = false;
    PrevPress = false;
    UpPress = false;
    DownPress = false;
    while (!check(AnyKeyPress)) { delay(10); }
}
