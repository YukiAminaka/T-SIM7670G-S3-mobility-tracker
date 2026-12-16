#include "IMUDriver.h"

#include <Arduino.h>
#include <Wire.h>
#include <SparkFun_BMI270_Arduino_Library.h>
#include <SerialLog.h>

// SparkFun の BMI270 クラスをヘッダに出さないため、実体はこのファイル内に閉じ込める
static BMI270 s_imu;

bool IMUDriver::begin(TwoWire& wire)
{
    return begin(wire, Config{});
}

bool IMUDriver::begin(TwoWire& wire, const Config& config, SemaphoreHandle_t i2cMutex)
{
    i2cMutex_ = i2cMutex;
    // setup() でタスク起動前に呼ぶ前提なので、初期化中は mutex を取らない
    return begin(wire, config);
}

bool IMUDriver::begin(TwoWire& wire, const Config& config)
{
    ready_ = false;
    i2cMutexTimeoutMs_ = config.i2cMutexTimeoutMs;

    int8_t err = BMI2_OK;
    err = s_imu.beginI2C(config.i2cAddress, wire);
    if (err != BMI2_OK) {
        LOG_PRINTF("IMUDriver: init failed (err=%d), retrying...\n", err);
        for (int i = 0; i < config.maxRetries; i++) {
            delay(config.retryDelayMs);
            err = s_imu.beginI2C(config.i2cAddress, wire);
            if (err == BMI2_OK) break;
        }
    }
    if (err != BMI2_OK) {
        LOG_PRINTF("IMUDriver: initialization failed after retries (err=%d)\n", err);
        lastError_ = err;
        return false;
    }

    if ((err = s_imu.setAccelODR(config.accelODR)) != BMI2_OK ||
        (err = s_imu.setGyroODR(config.gyroODR)) != BMI2_OK) {
        LOG_PRINTF("IMUDriver: ODR setup failed (err=%d)\n", err);
        lastError_ = err;
        return false;
    }

    LOG_PRINTLN("IMUDriver: initialized (BMI270)");
    lastError_ = BMI2_OK;
    ready_ = true;
    return true;
}

bool IMUDriver::update()
{
    if (!ready_) return false;

    if (i2cMutex_) {
        // 待ち時間に上限を設ける。取れなければこのサンプルは諦めて周期を守る
        if (xSemaphoreTake(i2cMutex_, pdMS_TO_TICKS(i2cMutexTimeoutMs_)) != pdTRUE) {
            return false;
        }
    }
    int8_t err = s_imu.getSensorData();
    if (i2cMutex_) xSemaphoreGive(i2cMutex_);

    if (err != BMI2_OK) {
        lastError_ = err;
        return false;
    }

    taskENTER_CRITICAL(&mutex_);
    data_.accelX = s_imu.data.accelX;
    data_.accelY = s_imu.data.accelY;
    data_.accelZ = s_imu.data.accelZ;
    data_.gyroX  = s_imu.data.gyroX;
    data_.gyroY  = s_imu.data.gyroY;
    data_.gyroZ  = s_imu.data.gyroZ;
    taskEXIT_CRITICAL(&mutex_);
    return true;
}

IMUSample IMUDriver::getData() const
{
    taskENTER_CRITICAL(&mutex_);
    IMUSample copy = data_;
    taskEXIT_CRITICAL(&mutex_);
    return copy;
}
