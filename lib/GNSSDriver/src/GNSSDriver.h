#pragma once
#include <cstdint>

class Stream;

struct GNSSData {
    int32_t lat_e7;   // Latitude  [deg * 1e7] (raw UBX value, no rounding)
    int32_t lon_e7;   // Longitude [deg * 1e7] (raw UBX value, no rounding)
    long altitude;    // mm
    uint8_t siv;      // Satellites used in the nav solution (NAV-PVT numSV); 0 until the first fix, not "in view"
    int32_t speed;   // ground speed, mm/s
    int32_t headMot; // heading of motion [deg * 1e-5], 0..360 deg; noisy at low speed
    // NAV-PVT's own verdict on the fix (flags.bits.gnssFixOK). siv alone is not
    // it: satellites can be in view without a usable fix, and a reader that
    // trusts speed has to know when speed means nothing.
    bool fixOk;
    // millis() when this NAV-PVT arrived. fixOk is the receiver's verdict at
    // that moment; if the UART stops, fixOk stays true, so readers must also
    // check this to tell a live fix from the last one received.
    uint32_t rxMillis;
};

struct GNSSTime {
    uint16_t year;
    uint8_t month;
    uint8_t day;
    uint8_t hour;
    uint8_t minute;
    uint8_t second;
    uint16_t millisecond;  // 0-999, from UBX NAV-PVT nano field
    bool valid;
    // millis() when this NAV-PVT was handed to us. The UTC fields above are the
    // epoch the receiver solved for, which is already in the past by the time we
    // read them; pairing them with this instead of a later millis() keeps the
    // UART transfer and our own polling delay out of the time base.
    uint32_t rxMillis;
};

// u-blox GNSS (UBX over UART) driver
//  - The UART is opened by the caller, e.g.
//      Serial2.setRxBufferSize(1024);
//      Serial2.begin(38400, SERIAL_8N1, RX_PIN, TX_PIN);
//    and passed to begin(). Do not use Serial1: it is the modem (SerialAT).
//  - Baud rate must match the receiver's UART1 setting (u-blox default 38400).
class GNSSDriver {
public:
    /// Upper bound on the gap between update() calls. Keeps the UART RX buffer
    /// from overflowing between reads (38400 baud ~= 3.8 bytes/ms, NAV-PVT is
    /// 108 bytes per frame at up to 20 Hz), so anything that drives update()
    /// (the GNSS task, waitForValidTime) has to come back well inside that.
    static constexpr unsigned long UART_DRAIN_INTERVAL_MS = 5;

    struct Config {
        uint16_t measurementRateMs = 50;  // 20Hz
        bool enableL5 = true;
        int maxRetries = 30;
        uint8_t minSIV = 4;
        unsigned long retryDelayMs = 1000;
        unsigned long pollIntervalMs = 500;
    };

    /// serial: a UART already begun by the caller (see class comment)
    bool begin(Stream& serial, const Config& config);

    /// Call in GNSS task loop to parse incoming UART data and dispatch callbacks
    void update();

    /// Thread-safe read of latest GNSS position data
    GNSSData getData() const;

    /// Thread-safe read of latest GNSS time
    GNSSTime getTime() const;

    /// Wait for valid GNSS time with timeout (blocking, use in setup only)
    bool waitForValidTime(unsigned long timeoutMs = 300000);

private:
    Config config_ = {};
};
