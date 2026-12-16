#pragma once
// LilyGO T-SIM7670G-S3 pin map
// 出典: LilyGo-Modem-Series/examples/*/utilities.h (LILYGO_T_SIM7670G_S3)

// --- Modem (SIM7670G) ---
#define MODEM_BAUDRATE              115200
#define MODEM_TX_PIN                11
#define MODEM_RX_PIN                10
#define MODEM_DTR_PIN               9
#define MODEM_RING_PIN              3
#define MODEM_RESET_PIN             17
#define MODEM_RESET_LEVEL           LOW
#define BOARD_PWRKEY_PIN            18
#define SerialAT                    Serial1

#define MODEM_POWERON_PULSE_WIDTH_MS   100
#define MODEM_POWEROFF_PULSE_WIDTH_MS  3000
#define MODEM_START_WAIT_MS            3000

// モデム側 GPIO で GNSS アンテナ電源を制御（ESP32 の GPIO ではない）
#define MODEM_GPS_ENABLE_GPIO       4
#define MODEM_GPS_ENABLE_LEVEL      1

// --- Board ---
#define BOARD_LED_PIN               12
#define LED_ON                      LOW
#define BOARD_BAT_ADC_PIN           4
#define BOARD_SOLAR_ADC_PIN         5

// --- microSD (SPI) ---
#define BOARD_MISO_PIN              47
#define BOARD_MOSI_PIN              14
#define BOARD_SCK_PIN               21
#define BOARD_SD_CS_PIN             13

// --- I2C (SIM-DC-Shield 等) ---
#define BOARD_SDA_PIN               2
#define BOARD_SCL_PIN               1

// --- External GNSS (u-blox, UART2) ---
// ヘッダの U0TXD(43)/U0RXD(44)。USB CDC On Boot なので UART0 は空いている。
// 注意: リセット直後の ROM ブートログが GPIO43 に出る（u-blox は読み捨てる）。
// Serial1 はモデム (SerialAT) なので使わないこと。
#define SerialGNSS                  Serial2
#define GNSS_BAUDRATE               38400   // u-blox UART1 デフォルト
#define GNSS_RX_PIN                 44      // ESP RX <- GNSS TX
#define GNSS_TX_PIN                 43      // ESP TX -> GNSS RX
#define GNSS_RX_BUFFER_SIZE         1024
