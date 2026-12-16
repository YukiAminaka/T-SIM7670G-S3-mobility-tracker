#include <Arduino.h>
#include "board_pins.h"

#define SerialMon Serial
#define TINY_GSM_DEBUG SerialMon
// #define DUMP_AT_COMMANDS   // AT コマンドを全部表示したい時に有効化

#include <TinyGsmClient.h>

#ifdef DUMP_AT_COMMANDS
#include <StreamDebugger.h>
StreamDebugger debugger(SerialAT, SerialMon);
TinyGsm modem(debugger);
#else
TinyGsm modem(SerialAT);
#endif

static void modemPowerOn()
{
    // Reset
    pinMode(MODEM_RESET_PIN, OUTPUT);
    digitalWrite(MODEM_RESET_PIN, !MODEM_RESET_LEVEL); delay(100);
    digitalWrite(MODEM_RESET_PIN, MODEM_RESET_LEVEL);  delay(2600);
    digitalWrite(MODEM_RESET_PIN, !MODEM_RESET_LEVEL);

    // DTR LOW = スリープさせない
    pinMode(MODEM_DTR_PIN, OUTPUT);
    digitalWrite(MODEM_DTR_PIN, LOW);

    // PWRKEY pulse
    pinMode(BOARD_PWRKEY_PIN, OUTPUT);
    digitalWrite(BOARD_PWRKEY_PIN, LOW);  delay(100);
    digitalWrite(BOARD_PWRKEY_PIN, HIGH); delay(MODEM_POWERON_PULSE_WIDTH_MS);
    digitalWrite(BOARD_PWRKEY_PIN, LOW);
}

void setup()
{
    SerialMon.begin(115200);
    delay(1000);
    SerialMon.println("T-SIM7670G-S3 mobility tracker");

    modemPowerOn();
    SerialAT.begin(MODEM_BAUDRATE, SERIAL_8N1, MODEM_RX_PIN, MODEM_TX_PIN);
    delay(MODEM_START_WAIT_MS);

    int retry = 0;
    while (!modem.testAT(1000)) {
        SerialMon.print(".");
        if (++retry > 30) {   // 応答がなければ再度 PWRKEY
            modemPowerOn();
            retry = 0;
        }
    }
    SerialMon.println();
    SerialMon.print("Modem: ");
    SerialMon.println(modem.getModemName());

    SerialMon.println("Enabling GNSS...");
    while (!modem.enableGPS(MODEM_GPS_ENABLE_GPIO, MODEM_GPS_ENABLE_LEVEL)) {
        SerialMon.print(".");
        delay(500);
    }
    SerialMon.println("GNSS enabled");
}

void loop()
{
    float lat = 0, lon = 0, speed = 0, alt = 0, accuracy = 0;
    int vsat = 0, usat = 0;
    int year = 0, month = 0, day = 0, hour = 0, min = 0, sec = 0;
    uint8_t fixMode = 0;

    if (modem.getGPS(&fixMode, &lat, &lon, &speed, &alt, &vsat, &usat, &accuracy,
                     &year, &month, &day, &hour, &min, &sec)) {
        SerialMon.printf("%04d-%02d-%02dT%02d:%02d:%02dZ fix=%u lat=%.6f lon=%.6f "
                         "alt=%.1f speed=%.1f sats=%d acc=%.1f\n",
                         year, month, day, hour, min, sec, fixMode,
                         lat, lon, alt, speed, vsat, accuracy);
    } else {
        SerialMon.println("No GNSS fix yet");
    }
    delay(5000);
}
