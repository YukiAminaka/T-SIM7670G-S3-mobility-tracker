#pragma once
#include <cstdint>
#include <freertos/FreeRTOS.h>
#include <freertos/portmacro.h>
#include <freertos/semphr.h>

class TwoWire;

struct IMUSample {
    float accelX, accelY, accelZ;   // [g]
    float gyroX, gyroY, gyroZ;      // [deg/s]
};

// BMI270 (I2C) ドライバ
//  - I2C バスは呼び出し側で Wire.begin(SDA, SCL) 済みのものを渡す
//  - 成否は戻り値で返し、失敗理由は lastError() で取れる
class IMUDriver {
public:
    struct Config {
        uint8_t i2cAddress = 0x68;  // BMI2_I2C_PRIM_ADDR (SDO=GND) / 0x69: SEC
        uint8_t accelODR   = 0x09;  // BMI2_ACC_ODR_200HZ
        uint8_t gyroODR    = 0x09;  // BMI2_GYR_ODR_200HZ
        int maxRetries     = 5;
        uint32_t retryDelayMs = 200;
        uint32_t i2cMutexTimeoutMs = 5;  // update() で I2C mutex を待つ上限
    };

    bool begin(TwoWire& wire);
    bool begin(TwoWire& wire, const Config& config);

    /// I2C バスを他のデバイス (RTC 等) と共有する場合はこちらを使う。
    /// mutex はこのドライバより長く生きていること。
    bool begin(TwoWire& wire, const Config& config, SemaphoreHandle_t i2cMutex);

    /// センサから 1 サンプル読み出して内部に保存する (1 つのタスクからだけ呼ぶ)。
    /// 未初期化・mutex 取得タイムアウト・通信失敗で false
    bool update();

    /// 最後に update() で読めたデータのコピーを返す (スレッドセーフ)
    IMUSample getData() const;

    bool isReady() const { return ready_; }

    // 最後に失敗した BMI270 API のエラーコード (BMI2_OK = 0)
    int8_t lastError() const { return lastError_; }

private:
    IMUSample data_ = {};
    mutable portMUX_TYPE mutex_ = portMUX_INITIALIZER_UNLOCKED;
    SemaphoreHandle_t i2cMutex_ = nullptr;
    uint32_t i2cMutexTimeoutMs_ = 5;
    volatile bool ready_ = false;
    volatile int8_t lastError_ = 0;
};
