#include <lvgl.h>
#include <stdio.h>
#include <unistd.h>
#include <atomic>
#include "MQTTAsync.h"
#include "bs_config.h"
#include "bs_data.h"
#include "cJSON.h"
#include "httplib.h"

namespace {
#define BS_CONFIG_KEY_WIFI_NAME "wifi_name"
#define BS_CONFIG_KEY_WIFI_STATE "wifi_state"
#define BS_CONFIG_KEY_MQTT_STATE "mqtt_state"
#define BS_CONFIG_KEY_SYSTEM_ID "system_id"

#define MQTT_ADDRESS "tcp://wx.saisaiwa.com:1883"
#define HTTP_ADDRESS "http://wx.saisaiwa.com"

MQTTAsync client;

typedef std::function<void()> AsyncTask;
std::vector<AsyncTask> asyncCallbacks;

void addTask(AsyncTask cb) {
    asyncCallbacks.push_back(std::move(cb));
}

void start_background_thread() {
    pthread_create(
        NULL, NULL,
        [](void* arg) -> void* {
            while (1) {
                if (!asyncCallbacks.empty()) {
                    auto task = std::move(asyncCallbacks.back());
                    asyncCallbacks.pop_back();
                    task();
                }
                usleep(100);
            }
            return nullptr;
        },
        NULL);
}

static std::unique_ptr<httplib::Client> createHttpClient() {
    auto httpClient = std::make_unique<httplib::Client>(HTTP_ADDRESS);
    httpClient->set_bearer_token_auth("photo-token-temp");
    return httpClient;
}

int messageArrived(void* /*context*/,
                   char* topicName,
                   int /*topicLen*/,
                   MQTTAsync_message* message) {
    if (!message) {
        return 1;  // nothing to consume
    }

    std::string payload;
    if (message->payload && message->payloadlen > 0) {
        payload.assign(static_cast<const char*>(message->payload),
                       static_cast<size_t>(message->payloadlen));
    }

    printf("[MQTT] message arrived: topic=%s, len=%d, payload=%s\n",
           topicName ? topicName : "(null)", message->payloadlen,
           payload.c_str());

    auto& dm = DataManager::GetInstance();
    dm.OnMqttCallback(topicName ? topicName : "", std::move(payload));
    MQTTAsync_freeMessage(&message);
    MQTTAsync_free(topicName);
    return 1;  // 消费消息
}

void deliveryComplete(void* /*context*/, MQTTAsync_token token) {
    printf("[MQTT] delivery complete, token=%d\n", token);
}

void connectionLost(void* /*context*/, char* cause) {
    printf("[MQTT] connection lost: %s\n", cause ? cause : "unknown");
}

void onSubscribeSuccess(void* /*context*/,
                        MQTTAsync_successData* /*response*/) {
    printf("[MQTT] subscribe success\n");
}

void onSubscribeFailure(void* /*context*/, MQTTAsync_failureData* response) {
    int code = response ? response->code : -1;
    const char* msg = (response && response->message) ? response->message : "";
    printf("[MQTT] subscribe failed: code=%d, msg=%s\n", code, msg);
}

void subscribeOnConnected() {
    BsConfig& conf = BsConfig::GetInstance();
    std::string systemId = conf.GetStringValue(BS_CONFIG_KEY_SYSTEM_ID);
    // 订阅当前设备ID下的所有下行消息
    std::string topic = std::string("photo/") + systemId + "/#";

    MQTTAsync_responseOptions opts = MQTTAsync_responseOptions_initializer;
    opts.onSuccess = onSubscribeSuccess;
    opts.onFailure = onSubscribeFailure;
    opts.context = nullptr;

    int rc = MQTTAsync_subscribe(client, topic.c_str(), /*qos=*/1, &opts);
    if (rc != MQTTASYNC_SUCCESS) {
        printf("[MQTT] start subscribe failed: rc=%d\n", rc);
    }
    MQTTAsync_subscribe(client, "photo/tool/#", /*qos=*/1, &opts);
}

void onConnected(void* /*context*/, char* cause) {
    printf("[MQTT] connected: %s\n", cause ? cause : "");
    BsConfig::GetInstance().SetIntValue(BS_CONFIG_KEY_MQTT_STATE, 1);
    subscribeOnConnected();
}

void onConnectSuccess(void* /*context*/, MQTTAsync_successData* /*response*/) {
    printf("[MQTT] connect success\n");
}

void onConnectFailure(void* /*context*/, MQTTAsync_failureData* response) {
    int code = response ? response->code : -1;
    const char* msg = (response && response->message) ? response->message : "";
    printf("[MQTT] connect failed: code=%d, msg=%s\n", code, msg);
    BsConfig::GetInstance().SetIntValue(BS_CONFIG_KEY_MQTT_STATE, 0);
}

void printf_response(httplib::Result& rsp) {
    if (rsp) {
        printf("[HTTP] status=%d, body=%s\n", rsp->status, rsp->body.c_str());
    } else {
        printf("[HTTP] request failed\n");
    }
}
};  // namespace

void start_mqtt() {
    BsConfig& conf = BsConfig::GetInstance();
    std::string systemId = conf.GetStringValue(BS_CONFIG_KEY_SYSTEM_ID);
    std::string clientId = std::string("SDL_") + systemId;

    int rc = MQTTAsync_create(&client, MQTT_ADDRESS, clientId.c_str(),
                              MQTTCLIENT_PERSISTENCE_NONE, nullptr);
    if (rc != MQTTASYNC_SUCCESS) {
        printf("[MQTT] create client failed: rc=%d\n", rc);
        return;
    }

    // 设置基本回调（丢失、到达、发送完成）
    MQTTAsync_setCallbacks(client, nullptr, connectionLost, messageArrived,
                           deliveryComplete);

    // 设置连接回调（用于自动重连后订阅）
    MQTTAsync_setConnected(client, nullptr, onConnected);

    MQTTAsync_connectOptions conn_opts = MQTTAsync_connectOptions_initializer;
    conn_opts.automaticReconnect = 1;
    conn_opts.minRetryInterval = 1;
    conn_opts.maxRetryInterval = 60;
    conn_opts.keepAliveInterval = 45;
    conn_opts.cleansession = 1;
    conn_opts.connectTimeout = 10;
    conn_opts.onSuccess = onConnectSuccess;
    conn_opts.onFailure = onConnectFailure;
    conn_opts.context = nullptr;

    rc = MQTTAsync_connect(client, &conn_opts);
    if (rc != MQTTASYNC_SUCCESS) {
        printf("[MQTT] start connect failed: rc=%d\n", rc);
        BsConfig::GetInstance().SetIntValue(BS_CONFIG_KEY_MQTT_STATE, 0);
    }

    start_background_thread();
}

network_info_t& DataManager::GetNetworkInfo() {
    BsConfig& bsConfig = BsConfig::GetInstance();
    networkInfo.wifiName = bsConfig.GetStringValue(BS_CONFIG_KEY_WIFI_NAME);
    networkInfo.isWifiConnect =
        bsConfig.GetIntValue(BS_CONFIG_KEY_WIFI_STATE) == 1;
    networkInfo.isMqttConnect =
        bsConfig.GetIntValue(BS_CONFIG_KEY_MQTT_STATE) == 1;
    networkInfo.systemId = bsConfig.GetStringValue(BS_CONFIG_KEY_SYSTEM_ID);
    return networkInfo;
}


void DataManager::ResetNetwork() {
   printf("[DataManager] ResetNetwork\n");
}


/**
 * @brief 获取电池状态数据
 */
msg_battery_t& DataManager::GetBatteryInfo() {
    int random_battery = std::rand() % 100;
    // bool random_status = std::rand() % 2 == 0;
    batteryInfo.percent = random_battery;
    batteryInfo.status = 1;
    return batteryInfo;
}

/**
 * @brief 获取环境状态数据
 */
msg_environment_t& DataManager::GetEnvironmentInfo() {
    int random_temperature = std::rand() % 25 + 10;
    int random_humidity = std::rand() % 50 + 40;
    environmentInfo.temperature = random_temperature;
    environmentInfo.humidity = random_humidity;
    return environmentInfo;
}

msg_wather_t& DataManager::GetWeatherData(bool forced) {
    std::unique_ptr<httplib::Client> http = createHttpClient();
    if (forced) {
        // 从配置中获取区域编码
        std::string adcode =
            BsConfig::GetInstance().GetStringValue(BS_CONFIG_KEY_ADCODE);
        if (adcode.empty()) {
            printf("[DataManager] adcode is empty\n");
            // 获取默认区域编码
            auto rsp = http->Get("/iot/adcode");
            printf_response(rsp);
            if (rsp && rsp->status == 200) {
                // 解析JSON响应，提取adcode
                cJSON* root = cJSON_Parse(rsp->body.c_str());
                if (root) {
                    cJSON* adcodeItem = cJSON_GetObjectItem(root, "adcode");
                    if (adcodeItem && cJSON_IsString(adcodeItem)) {
                        adcode = adcodeItem->valuestring;
                        // 保存到配置中
                        BsConfig::GetInstance().SetStringValue(
                            BS_CONFIG_KEY_ADCODE, adcode);
                    }
                    cJSON_Delete(root);
                }
            }
        }
        if (adcode.empty()) {
            printf("[DataManager] adcode is empty after get default\n");
            return weatherData;
        }
        // 请求天气数据
        auto rsp = http->Post("/iot/weather?adcode=" + adcode);
        printf_response(rsp);
        if (rsp && rsp->status == 200) {
            cJSON* root = cJSON_Parse(rsp->body.c_str());
            if (root) {
                auto get_str = [&](const char* name) -> std::string {
                    cJSON* item = cJSON_GetObjectItem(
                        cJSON_GetObjectItem(root, "result"), name);
                    if (item) {
                        if (cJSON_IsString(item) && item->valuestring) {
                            return item->valuestring;
                        }
                        if (cJSON_IsNumber(item)) {
                            return std::to_string(item->valuedouble);
                        }
                    }
                    return std::string();
                };

                weatherData.adcode = adcode;
                weatherData.province = get_str("province");
                weatherData.city = get_str("city");
                weatherData.weather = get_str("weather");
                weatherData.winddirection = get_str("winddirection");
                weatherData.windpower = get_str("windpower");
                weatherData.temperature = get_str("temperature");
                weatherData.humidity = get_str("humidity");
                weatherData.reporttime = get_str("reporttime");

                cJSON_Delete(root);

                AppBus().publish(
                    BusNotice{BS_EVENT_TYPE_NOTICE_WEATHER_UPDATE});
            }
        }
    }
    return weatherData;
}

void DataManager::updatePicture() {
    addTask([this]() {
        std::unique_ptr<httplib::Client> http = createHttpClient();
        std::string system_id =
            BsConfig::GetInstance().GetStringValue(BS_CONFIG_KEY_SYSTEM_ID);
        auto rsp = http->Get("/image/get/bins?iot_id=" + system_id);
        printf_response(rsp);
        if (!(rsp && rsp->status == 200)) {
            return;
        }
        std::vector<entity_picture_t> new_pics;

        cJSON* root = cJSON_Parse(rsp->body.c_str());
        if (root) {
            int state = getJsonKeyToInt(root, "state");
            cJSON* items = cJSON_GetObjectItem(root, "result");
            if (state != 200) {
                printf("[DataManager] updatePicture state error, state: %d\n",
                       state);
                cJSON_Delete(root);
                return;
            }
            if (items && cJSON_IsArray(items)) {
                for (int i = 0; i < cJSON_GetArraySize(items); i++) {
                    cJSON* item = cJSON_GetArrayItem(items, i);
                    if (item) {
                        entity_picture_t pic;
                        pic.picture_base_info.alias =
                            getJsonKeyToStr(item, "alias");
                        pic.picture_base_info.filename =
                            getJsonKeyToStr(item, "fileName");
                        pic.picture_base_info.filesize =
                            std::to_string(getJsonKeyToInt(item, "fileSize"));
                        pic.picture_base_info.url =
                            getJsonKeyToStr(item, "url");
                        new_pics.push_back(std::move(pic));
                    }
                }
            }
            cJSON_Delete(root);
        }
        http.reset();
        handleSyncPictureBin(new_pics);
    });
}

bool DataManager::downloadPicture(entity_picture_t& pic) {
    if (pic.picture_base_info.url.empty()) {
        return false;
    }
    pic.filepath = ("S:" + pic.picture_base_info.alias + ".bin");
    lv_fs_file_t fs;
    lv_fs_res_t ret = lv_fs_open(&fs, pic.filepath.c_str(), LV_FS_MODE_WR);
    if (ret != LV_FS_RES_OK) {
        printf(
            "[DataManager] downloadPicture open file failed, filepath: %s, "
            "ret: %d\n",
            pic.filepath.c_str(), ret);
        return false;
    }
    std::unique_ptr<httplib::Client> http = createHttpClient();
    auto rsp = http->Get("/img/download?path=" + pic.picture_base_info.url);
    if (rsp && rsp->status == 200) {
        uint32_t bw = 0;
        ret = lv_fs_write(&fs, rsp->body.c_str(), rsp->body.size(), &bw);
        if (ret != LV_FS_RES_OK) {
            printf(
                "[DataManager] downloadPicture write file failed, filepath: "
                "%s, "
                "ret: %d\n",
                pic.filepath.c_str(), ret);
            lv_fs_close(&fs);
            return false;
        }
        printf(
            "[DataManager] downloadPicture write file success, filepath: %s, "
            "bw: %d\n",
            pic.filepath.c_str(), bw);
    } else {
        printf_response(rsp);
        lv_fs_close(&fs);
        return false;
    }
    lv_fs_close(&fs);
    return true;
}

void DataManager::SpeechText(const std::string& text) {
    printf("[DataManager] SpeechText, text: %s\n", text.c_str());
}