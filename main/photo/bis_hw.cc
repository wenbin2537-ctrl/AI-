#include "bis_hw.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define TAG "BisHw"

void BisHw::Init(i2c_master_bus_handle_t i2c_bus,
                 AdcBatteryMonitor* battery_monitor) {
    i2c_bus_ = i2c_bus;
    battery_monitor_ = battery_monitor;
    sht40_ = new Sht40Sensor(i2c_bus);
}

BisHw::~BisHw() {
    if (sht40_ != nullptr) {
        delete sht40_;
    }
}

void BisHw::GetBatteryInfo(battery_info_t* info) {
    if (info == nullptr) {
        ESP_LOGE(TAG, "MAX17048 not initialized or invalid info pointer");
        return;
    }
    if (battery_monitor_ == nullptr) {
        ESP_LOGE(TAG, "ADC not initialized");
        info->voltage = 0.0f;
        info->percent = 0.0f;
        info->is_charging = false;
        return;
    }
    cache_battery_info_.percent = battery_monitor_->GetBatteryLevel();
    cache_battery_info_.is_charging = batter_power_state_;
    cache_battery_info_.is_discharging = battery_monitor_->IsDischarging();
    info->percent = cache_battery_info_.percent;
    info->is_charging = cache_battery_info_.is_charging;
    info->is_discharging = cache_battery_info_.is_discharging;
}

void BisHw::GetBatteryInfoCache(battery_info_t* info) {
    if (info == nullptr) {
        ESP_LOGE(TAG, "MAX17048 not initialized or invalid info pointer");
        return;
    }
    info->percent = cache_battery_info_.percent;
    info->is_charging = batter_power_state_;
    info->is_discharging = cache_battery_info_.is_discharging;
}

void BisHw::OnBatterPowerChange(bool state) {
    ESP_LOGI(TAG, "Battery power state changed: %s",
             state ? "Connected" : "Disconnected");
    batter_power_state_ = state;
}

void BisHw::GetEnvInfo(env_info_t* info) {
    if (sht40_ == nullptr || info == nullptr) {
        ESP_LOGE(TAG, "SHT40 not initialized or invalid info pointer");
        return;
    }

    if (!sht40_->ReadData(&cache_env_info_.temperature,
                          &cache_env_info_.humidity)) {
        ESP_LOGW(TAG, "GetEnvInfo Failed to read data from SHT40");
    }
    info->temperature = cache_env_info_.temperature;
    info->humidity = cache_env_info_.humidity;
}

void BisHw::GetEnvInfoCache(env_info_t* info) {
    if (info == nullptr) {
        ESP_LOGE(TAG, "Invalid info pointer");
        return;
    }
    info->temperature = cache_env_info_.temperature;
    info->humidity = cache_env_info_.humidity;
}

Sht40Sensor::Sht40Sensor(i2c_master_bus_handle_t i2c_bus) : i2c_bus_(i2c_bus) {
    const i2c_device_config_t device = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = SHT40_I2C_ADDR,
        .scl_speed_hz = 100000,
    };
    esp_err_t ret = i2c_master_bus_add_device(i2c_bus_, &device, &device_);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "SHT40 add device failed: %d", (int)ret);
        device_ = nullptr;
    }
}

// Calculate CRC
static uint8_t sht_crc8(const uint8_t* data, size_t len) {
    const uint8_t crc8_polynomial = 0x31;
    uint8_t crc = 0xFF;

    /* Calculate 8-bit checksum for given polynomial */
    for (uint16_t index = 0; index < len; index++) {
        crc ^= data[index];
        for (uint8_t crc_bit = 8U; crc_bit > 0U; crc_bit--) {
            crc = ((crc & 0x80U) != 0U) ? ((crc << 1) ^ crc8_polynomial)
                                        : (crc << 1);
        }
    }
    return crc;
}

bool Sht40Sensor::ReadData(float* temperature, float* humidity) {
    if (i2c_bus_ == nullptr || device_ == nullptr || temperature == nullptr ||
        humidity == nullptr) {
        ESP_LOGE(TAG, "SHT40 not initialized or invalid pointers");
        return false;
    }

    uint8_t cmd[1] = {0xFD};  // High repeatability measurement command
    if (i2c_master_transmit(device_, cmd, sizeof(cmd), pdMS_TO_TICKS(1000)) !=
        ESP_OK) {
        ESP_LOGE(TAG, "Failed to send measurement command to SHT40");
        return false;
    }

    vTaskDelay(pdMS_TO_TICKS(10));

    uint8_t data[6] = {0};
    esp_err_t rcv =
        i2c_master_receive(device_, data, sizeof(data), pdMS_TO_TICKS(1000));
    for (uint8_t i = 0; i < 3 && rcv != ESP_OK; i++) {
        rcv = i2c_master_receive(device_, data, sizeof(data),
                                 pdMS_TO_TICKS(1000));
    }
    if (rcv != ESP_OK) {
        ESP_LOGE(TAG, "Failed to read data from SHT40");
        return false;
    }

    // CRC 校验（温度与湿度各 2 字节 + 1 字节 CRC）
    if (sht_crc8(&data[0], 2) != data[2] || sht_crc8(&data[3], 2) != data[5]) {
        ESP_LOGW(TAG, "SHT40 CRC check failed");
        return false;
    }

    // Calculate temperature and humidity
    uint16_t raw_temp = (data[0] << 8) | data[1];
    uint16_t raw_hum = (data[3] << 8) | data[4];

    *temperature = -45.0f + 175.0f * (static_cast<float>(raw_temp) / 65535.0f);
    *humidity = 100.0f * (static_cast<float>(raw_hum) / 65535.0f);

    // 合理范围保护，过滤偶发异常
    if (*temperature < -40.0f)
        *temperature = -40.0f;
    if (*temperature > 125.0f)
        *temperature = 125.0f;
    if (*humidity < 0.0f)
        *humidity = 0.0f;
    if (*humidity > 100.0f)
        *humidity = 100.0f;

    return true;
}

Sht40Sensor::~Sht40Sensor() {
    if (device_ != nullptr) {
        i2c_master_bus_rm_device(device_);
        device_ = nullptr;
    }
}