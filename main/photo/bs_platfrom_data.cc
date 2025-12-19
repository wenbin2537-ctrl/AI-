#include <cJSON.h>
#include <esp_log.h>
#include <wifi_station.h>
#include <map>
#include <memory>
#include <sstream>
#include <vector>
#include "application.h"
#include "bis_app.h"
#include "bis_hw.h"
#include "board.h"
#include "bs_config.h"
#include "bs_data.h"
#include "protocol.h"
#include "psram_allocator.h"
#include "wifi_board.h"

#define TAG "DataManager"

namespace {
env_info_t env;
battery_info_t battery;
esp::vector<char> tts_audio_data;

std::unique_ptr<Http> SetupHttp(bool isJson = true);

std::unique_ptr<Http> SetupHttp(bool isJson) {
    auto& board = Board::GetInstance();
    auto network = board.GetNetwork();
    auto http = network->CreateHttp(6);
    http->SetHeader("Client-Id", board.GetUuid());
    http->SetHeader("Content-Type", isJson ? "application/json" : "application/x-www-form-urlencoded");
    http->SetHeader("Authorization", "Bearer photo-token-esp");
    return http;
}

std::string join_url(const std::string& path,
                     std::map<std::string, std::string> params) {
    std::stringstream ss;
    ss << HTTP_SERVER_BASE_URL << path;
    if (!params.empty()) {
        ss << "?";
        for (auto it = params.begin(); it != params.end(); ++it) {
            ss << it->first << "=" << it->second;
            if (std::next(it) != params.end()) {
                ss << "&";
            }
        }
    }
    return ss.str();
}

}  // namespace

network_info_t& DataManager::GetNetworkInfo() {
    BisApp& app = BisApp::GetInstance();
    auto& wifi_station = WifiStation::GetInstance();
    networkInfo.wifiName =
        wifi_station.GetSsid().empty() ? "N/A" : wifi_station.GetSsid();
    networkInfo.isWifiConnect = wifi_station.IsConnected();
    networkInfo.isMqttConnect = app.GetNetworkMqtt().IsConnected();
    networkInfo.systemId = app.GetNetworkMqtt().GetLocalMacAddress();
    return networkInfo;
}


void DataManager::ResetNetwork() {
    BisApp::GetInstance().GetNetworkMqtt().Disconnect();
   auto* wifi = dynamic_cast<WifiBoard*>(&Board::GetInstance());
   if(wifi){
       wifi->ResetWifiConfiguration();
   }
}



msg_environment_t& DataManager::GetEnvironmentInfo() {
    BisHw::GetInstance().GetEnvInfoCache(&env);
    environmentInfo.temperature = env.temperature;
    environmentInfo.humidity = env.humidity;
    return environmentInfo;
}

msg_battery_t& DataManager::GetBatteryInfo() {
    BisHw::GetInstance().GetBatteryInfoCache(&battery);
    batteryInfo.percent = battery.percent;
    batteryInfo.status = battery.is_charging;
    return batteryInfo;
}

void DataManager::updatePicture() {
    BisApp::GetInstance().AddAsyncTask([this]() {
        auto mac = BisApp::GetInstance().GetNetworkMqtt().GetLocalMacAddress();
        auto http = SetupHttp();
        std::string url = join_url("/image/get/bins", {{"iot_id", mac}});
        if (!http->Open("GET", url)) {
            ESP_LOGE(TAG, "Failed to open HTTP connection");
            return;
        }

        auto status_code = http->GetStatusCode();
        if (status_code != 200) {
            ESP_LOGE(TAG, "HttpRequestFailed:/image/get/bins, status code: %d",
                     status_code);
            return;
        }

        std::string data = http->ReadAll();
        http->Close();

        ESP_LOGI(TAG, "Get bins data: %s", data.c_str());
        std::vector<entity_picture_t> new_pics;

        cJSON* root = cJSON_Parse(data.c_str());
        if (root) {
            int state = getJsonKeyToInt(root, "state");
            cJSON* items = cJSON_GetObjectItem(root, "result");
            if (state != 200) {
                ESP_LOGE(TAG, "updatePicture state error, state: %d", state);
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
            handleSyncPictureBin(new_pics);
        }
    });
}

bool DataManager::downloadPicture(entity_picture_t& pic) {
    if (pic.picture_base_info.url.empty()) {
        return false;
    }
    pic.filepath = ("S:" + pic.picture_base_info.alias + ".bin");
    auto http = SetupHttp();
    if (!http->Open("GET", join_url("/img/download",
                                    {{"path", pic.picture_base_info.url}}))) {
        ESP_LOGE(TAG, "[DataManager] Failed to open HTTP connection\n");
        return false;
    }
    if (http->GetStatusCode() != 200) {
        ESP_LOGE(TAG, "Failed to get firmware, status code: %d",
                 http->GetStatusCode());
        return false;
    }
    size_t content_length = http->GetBodyLength();
    if (content_length == 0) {
        ESP_LOGE(TAG, "Failed to get content length");
        return false;
    }
    // 打开一个文件句柄
    lv_fs_file_t fs;
    lv_fs_res_t ret = lv_fs_open(&fs, pic.filepath.c_str(), LV_FS_MODE_WR);
    if (ret != LV_FS_RES_OK) {
        ESP_LOGE(
            TAG,
            "[DataManager] downloadPicture open file failed, filepath: %s, "
            "ret: %d\n",
            pic.filepath.c_str(), ret);
        return false;
    }

    char buffer[512] = {0};
    uint32_t bw = 0;
    bool err = false;
    while (true) {
        int ret = http->Read(buffer, sizeof(buffer));
        if (ret < 0) {
            ESP_LOGE(TAG, "Failed to read HTTP data: %s", esp_err_to_name(ret));
            err = true;
            break;
        }
        if (ret == 0) {
            break;
        }
        ret = lv_fs_write(&fs, buffer, ret, &bw);
        if (ret != LV_FS_RES_OK) {
            err = true;
            ESP_LOGE(
                TAG,
                "[DataManager] downloadPicture write file failed, filepath: "
                "%s, "
                "ret: %d\n",
                pic.filepath.c_str(), ret);
            break;
        }
    }
    lv_fs_close(&fs);
    return !err;
}

msg_wather_t& DataManager::GetWeatherData(bool forced) {
    if (forced) {
        // 从配置中获取区域编码
        std::string adcode =
            BsConfig::GetInstance().GetStringValue(BS_CONFIG_KEY_ADCODE);
        if (adcode.empty()) {
            auto http = SetupHttp();
            printf("[DataManager] adcode is empty\n");
            // 获取默认区域编码
            if (!http->Open("GET", join_url("/iot/adcode", {}))) {
                printf("[DataManager] Failed to open HTTP connection\n");
                return weatherData;
            }
            auto status_code = http->GetStatusCode();
            if (status_code != 200) {
                ESP_LOGE(TAG, "HttpRequestFailed:/iot/adcode, status code: %d",
                         status_code);
                return weatherData;
            }
            std::string data = http->ReadAll();
            http->Close();
            // 解析JSON响应，提取adcode
            cJSON* root = cJSON_Parse(data.c_str());
            if (root) {
                cJSON* adcodeItem = cJSON_GetObjectItem(root, "adcode");
                if (adcodeItem && cJSON_IsString(adcodeItem)) {
                    adcode = adcodeItem->valuestring;
                    // 保存到配置中
                    BsConfig::GetInstance().SetStringValue(BS_CONFIG_KEY_ADCODE,
                                                           adcode);
                }
                cJSON_Delete(root);
            }
        }
        if (adcode.empty()) {
            printf("[DataManager] adcode is empty after get default\n");
            return weatherData;
        }
        // 请求天气数据
        auto http = SetupHttp();
        std::stringstream os;
        os << "{\"adcode\":\"" << adcode << "\"}";
        http->SetContent(os.str());
        if (!http->Open("POST",
                        join_url("/iot/weather", {{"adcode", adcode}}))) {
            printf("[DataManager] Failed to open HTTP connection\n");
            return weatherData;
        }
        auto status_code = http->GetStatusCode();
        if (status_code != 200) {
            ESP_LOGE(TAG, "HttpRequestFailed:/iot/weather, status code: %d",
                     status_code);
            return weatherData;
        }
        std::string data = http->ReadAll();
        http->Close();

        cJSON* root = cJSON_Parse(data.c_str());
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

            AppBus().publish(BusNotice{BS_EVENT_TYPE_NOTICE_WEATHER_UPDATE});
        }
    }
    return weatherData;
}

void DataManager::SpeechText(const std::string& text) {
    printf("[DataManager] SpeechText, text: %s\n", text.c_str());
    auto& app = Application::GetInstance();
    app.SetDeviceState(DeviceState::kDeviceStateIdle);
    BisApp::GetInstance().AddAsyncTask([this, text]() {
        auto& audio_service = Application::GetInstance().GetAudioService();
        tts_audio_data.clear();
        auto http = SetupHttp();
        std::string url = join_url("/ai/tts", {});
        std::stringstream os;
        os << "{\"text\":\"" << text << "\"}";
        http->SetContent(os.str());
        if (!http->Open("POST", url)) {
            ESP_LOGE(TAG, "Failed to open HTTP connection");
            return;
        }
        if (http->GetStatusCode() != 200) {
            ESP_LOGE(TAG, "Failed to get firmware, status code: %d",
                     http->GetStatusCode());
            return;
        }
        size_t content_length = http->GetBodyLength();
        if (content_length == 0) {
            ESP_LOGE(TAG, "Failed to get content length");
            return;
        }
        tts_audio_data.resize(content_length);
        char buffer[512] = {0};
        bool err = false;
        while (true) {
            int ret = http->Read(buffer, sizeof(buffer));
            if (ret < 0) {
                ESP_LOGE(TAG, "Failed to read HTTP data: %s",
                         esp_err_to_name(ret));
                err = true;
                break;
            }
            if (ret == 0) {
                break;
            }
            for (size_t i = 0; i < static_cast<size_t>(ret); i++) {
                tts_audio_data.push_back(buffer[i]);
            }
        }
        http->Close();
        // ESP_LOGI(TAG, "Read %d bytes", tts_audio_data.size());
        if (err) {
            return;
        }
        audio_service.PlaySound({tts_audio_data.data(), tts_audio_data.size()});
    });
}
