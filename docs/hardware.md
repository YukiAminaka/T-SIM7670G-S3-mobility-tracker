## ハードウェア構成

ボード: LilyGO T-SIM7670G-S3（ESP32-S3 + SIMCom SIM7670G）。ピン定義は [include/board_pins.h](../include/board_pins.h)。

| モジュール | 接続 | ピン (ESP32-S3) |
|-----------|------|------|
| GNSS (u-blox NEO-F10N, 外付け) | UART2 (`Serial2`), 38400bps | RX=GPIO44 ← GNSS TX, TX=GPIO43 → GNSS RX（ヘッダの U0RXD/U0TXD） |
| SIM7670G (SIMCom, 基板内蔵) | UART1 (`Serial1`), 115200bps | RX=GPIO10, TX=GPIO11 |
| IMU (BMI270, 外付け) | I2C | SDA=GPIO2, SCL=GPIO1 |

- GPIO43 にはリセット直後に ESP32-S3 の ROM ブートログが出る（u-blox は読み捨てるので実害なし）。
