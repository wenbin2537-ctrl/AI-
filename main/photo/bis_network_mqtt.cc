#include "bis_network_mqtt.h"
#include <esp_err.h>
#include "application.h"
#include "bis_hw.h"
#include "board.h"
#include "esp_log.h"
#include "esp_mac.h"
#include "sd_store.h"
#include "bs_data.h"
#include "sstream"

static const char* TAG = "BisNetworkMqtt";

BisNetworkMqtt::BisNetworkMqtt() {}

BisNetworkMqtt::~BisNetworkMqtt() {
    Disconnect();
}

void BisNetworkMqtt::Connection(std::string server,
                                int broker_port,
                                std::string client_id) {
    if (mqtt_ == nullptr) {
        mqtt_ = Board::GetInstance().GetNetwork()->CreateMqtt(1);
    }
    if (mqtt_->IsConnected()) {
        return;
    }
    mqtt_->OnConnected([this]() {
        ESP_LOGI(TAG, "MQTT connected");
        Application::GetInstance().Schedule([this]() {
            std::string mac = GetLocalMacAddress();
            std::string topic = std::string("photo/") + mac + "/#";
            mqtt_->Subscribe(topic.c_str(), 1);
            mqtt_->Subscribe("photo/tool/#", 1);
        });
    });
    mqtt_->OnMessage(
        [this](const std::string& topic, const std::string& payload) {
            // ESP_LOGI(TAG, "OnMessage: %s, %s", topic.c_str(), payload.c_str());
            auto& dm = DataManager::GetInstance();
            dm.OnMqttCallback(std::move(topic), std::move(payload));
        });
    mqtt_->Connect(server, broker_port, client_id, "", "");
}

void BisNetworkMqtt::Disconnect() {
    if (mqtt_ != nullptr) {
        mqtt_->Disconnect();
    }
    mqtt_ = nullptr;
}

bool BisNetworkMqtt::IsConnected() {
    return mqtt_ != nullptr && mqtt_->IsConnected();
}

void BisNetworkMqtt::PublishGenerator(const std::string& topic,
                                      const std::string& payload) {
    if (mqtt_ == nullptr || !mqtt_->IsConnected()) {
        ESP_LOGW(TAG, "MQTT not connected, cannot publish");
        return;
    }
    mqtt_->Publish(topic, payload, 1);
}


void BisNetworkMqtt::Publish(const std::string& prefix, const std::string& payload) {
    if (mqtt_ == nullptr || !mqtt_->IsConnected()) {
        ESP_LOGW(TAG, "MQTT not connected, cannot publish");
        return;
    }
    std::stringstream ss;
    ss << "photo/" << GetLocalMacAddress() << "/" << prefix;
    std::string topic = ss.str();
    mqtt_->Publish(topic, payload, 1);
}

const std::string BisNetworkMqtt::GetLocalMacAddress() {
    // Get MAC and use it to generate a unique SSID
    uint8_t mac[6];
#if CONFIG_IDF_TARGET_ESP32P4
    esp_wifi_get_mac(WIFI_IF_AP, mac);
#else
    ESP_ERROR_CHECK(esp_read_mac(mac, ESP_MAC_WIFI_STA));
#endif
    char ssid[32];
    snprintf(ssid, sizeof(ssid), "%s-%02X%02X", "esp", mac[4], mac[5]);
    return std::string(ssid);
}
