#include "bis_app.h"
#include "application.h"
#include "bs_config.h"
#include "device_state_event.h"
#include "esp_log.h"
#include "lv_flashfs.h"
#include "lv_localfs.h"
#include "widget_util.h"

#include "bs_config.h"
#include "screen_main_style1.h"
#include "screen_main_style2.h"
#include "screen_setting.h"

#define TAG "BisApp"
#define CHECK_CONFIGURATION_KEY "_Sck"
#define SCREEN_XIAOZHI "xiaozhi_screen"
#define ASYNC_TASK_EVENT (1 << 0)

BisApp::BisApp() {
    Board::GetInstance();
    InitAsyncTask();
    InitConfig();
    InitPage();

    DeviceStateEventManager::GetInstance().RegisterStateChangeCallback(
        [this](DeviceState previous, DeviceState current) {
            ESP_LOGI(TAG, "====>>>>> Device state changed from %d to %d",
                     previous, current);
            AddAsyncTask([this, current]() {
                if (current == kDeviceStateIdle) {
                    if (!network_mqtt_.IsConnected()) {
                        auto mac = network_mqtt_.GetLocalMacAddress();
                        network_mqtt_.Connection(MQTT_SERVER_ADDRESS,
                                                 MQTT_SERVER_PORT, mac);
                        ESP_LOGI(TAG, "Connected to MQTT broker Cliend ID: %s",
                                 mac.c_str());
                        // 首次请求天气数据
                        DataManager::GetInstance().GetWeatherData(true);
                        // 同步照片数据
                        DataManager::GetInstance().updatePicture();
                    }
                    // 如果是空闲状态切换到相册界面
                    if (!isPhotoScreen) {
                        isPhotoScreen = true;
                        ScreenStackManage::GetInstance().LoadDesktopScreen(
                            LV_SCR_LOAD_ANIM_FADE_IN, 300, 0, false);
                        ScreenStackManage::GetInstance().DestroyScreen(
                            ScreenDef::SETTING_NAME);
                    }
                } else if (current == kDeviceStateSpeaking ||
                           current == kDeviceStateListening) {
                    if (BsConfig::GetInstance().GetIntValue(
                            BS_CONFIG_KEY_XIAOZHI_UI_AUTO)) {
                        // 如果正在说话切换到小智界面
                        if (isPhotoScreen) {
                            isPhotoScreen = false;
                            ScreenStackManage::GetInstance().StartScreen(
                                SCREEN_XIAOZHI);
                        }
                    }
                }
            });
        });

    // 首次先读取下数据进行缓存
    BisHw& hw = BisHw::GetInstance();
    hw.GetBatteryInfo(&battery_info_);
    hw.GetEnvInfo(&env_info_);
    const esp_timer_create_args_t timer_args = {
        .callback =
            [](void* arg) {
                auto self = static_cast<BisApp*>(arg);
                BisHw& hw = BisHw::GetInstance();
                hw.GetBatteryInfo(&self->battery_info_);
                hw.GetEnvInfo(&self->env_info_);

                std::ostringstream oss;
                oss << "{\"battery\":" << self->battery_info_.percent
                    << ",\"is_charging\":" << self->battery_info_.is_charging
                    << ",\"temp\":" << self->env_info_.temperature
                    << ",\"humidity\":" << self->env_info_.humidity << "}";

                self->network_mqtt_.Publish("env", oss.str());

                // 打印这些传感器数据
                // ESP_LOGI(TAG,
                //          "Battery: %.1f%%, IsCharging: %d | Temp: %.2fC, "
                //          "Humidity: %.2f%%",
                //          self->battery_info_.percent,
                //          self->battery_info_.is_charging,
                //          self->env_info_.temperature,
                //          self->env_info_.humidity);
            },
        .arg = this,
        .dispatch_method = ESP_TIMER_TASK,
        .name = "bis_sensor_timer",
        .skip_unhandled_events = true,
    };
    ESP_ERROR_CHECK(esp_timer_create(&timer_args, &hw_timer));
}

BisApp::~BisApp() {
    network_mqtt_.Disconnect();
    vEventGroupDelete(event_group_);
    if (hw_timer != nullptr) {
        esp_timer_stop(hw_timer);
        esp_timer_delete(hw_timer);
    }
}

void BisApp::InitAsyncTask() {
    event_group_ = xEventGroupCreate();
    xTaskCreatePinnedToCore(
        [](void* arg) {
            ((BisApp*)arg)->_AsyncLooper();
            vTaskDelete(NULL);
        },
        "Async", 2048 * 4, this, 1, &async_task_handle_, 1);
}

void BisApp::_AsyncLooper() {
    while (true) {
        auto bits = xEventGroupWaitBits(event_group_, ASYNC_TASK_EVENT, pdTRUE,
                                        pdFALSE, portMAX_DELAY);
        if (bits & ASYNC_TASK_EVENT) {
            std::unique_lock<std::mutex> lock(async_task_mutex_);
            if (!async_tasks_.empty()) {
                auto tasks = std::move(async_tasks_);
                lock.unlock();
                for (auto& task : tasks) {
                    task();
                }
            }
        }
    }
}

void BisApp::AddAsyncTask(std::function<void()> task) {
    {
        std::lock_guard<std::mutex> lock(async_task_mutex_);
        async_tasks_.push_back(std::move(task));
    }
    xEventGroupSetBits(event_group_, ASYNC_TASK_EVENT);
}

void BisApp::InitConfig() {
    // 初始化LVGL的本地文件系统
    std::string fs_letter = "S";
    LvLocalFs::GetInstance().InitLVFS(fs_letter);
    fs_letter = "F";
    LvFlashFs::GetInstance().InitLVFS(fs_letter);

    // 判断是否有默认配置
    BsConfig& config = BsConfig::GetInstance();
    if (config.GetIntValue(CHECK_CONFIGURATION_KEY) == BS_CONFIG_INT_UNKNOWN) {
        // 如果没有默认配置，设置默认配置
        config.SetIntValue(CHECK_CONFIGURATION_KEY, 1);
        config.SetIntValue(BS_CONFIG_KEY_DESKTOP_STYLE, 0);
        config.SetIntValue(BS_CONFIG_KEY_ROTATE_AUTO, 1);
        config.SetIntValue(BS_CONFIG_KEY_ROTATE_AUTO_DELAY, 5);
        config.SetIntValue(BS_CONFIG_KEY_XIAOZHI_UI_AUTO, 1);
    }

    auto& gm = DataManager::GetInstance();
    // 加载图片
    gm.InitLoadPicture();
    if (gm.GetPictures().empty()) {
        ESP_LOGI(TAG, "没有图片可以加载");
    } else {
        ESP_LOGI(TAG, "加载图片成功，共 %d 张", gm.GetPictures().size());
    }
    // 加载完成后最后在绑定GalleryManager和配置
    GalleryManager::GetInstance().AttachSource(&gm.GetPictures());
    GalleryManager::GetInstance().ConfigureCache(1, 1, 1, true);

    // 开启视图事件处理监听
    ViewEventHandling::GetInstance().StartListener();
}

void BisApp::InitPage() {
    // 初始化页面
    auto& ssm = ScreenStackManage::GetInstance();
    ssm.RegisterScreenFactory(
        SCREEN_XIAOZHI,
        [this]() -> std::shared_ptr<WidgetBase> { return xaozhi_screen; });
    ssm.RegisterScreenFactory(
        ScreenDef::DESKTOP_1_NAME, []() -> std::shared_ptr<ScreenMainStyle1> {
            lv_obj_t* root = lv_obj_create(nullptr);
            return std::make_shared<ScreenMainStyle1>(root);
        });
    ssm.RegisterScreenFactory(
        ScreenDef::DESKTOP_2_NAME, []() -> std::shared_ptr<ScreenMainStyle2> {
            lv_obj_t* root = lv_obj_create(nullptr);
            return std::make_shared<ScreenMainStyle2>(root);
        });
    ssm.RegisterScreenFactory(ScreenDef::SETTING_NAME,
                              []() -> std::shared_ptr<ScreenSetting> {
                                  lv_obj_t* root = lv_obj_create(nullptr);
                                  return std::make_shared<ScreenSetting>(root);
                              });
}

void BisApp::SendTestMessage(std::string msg) {
    network_mqtt_.Publish("test", msg);
}

void BisApp::StartUI() {
    xaozhi_screen = std::make_shared<XiaozhiScreen>(lv_screen_active());

    // 测试代码
    // isPhotoScreen = true;
    // ScreenStackManage::GetInstance().LoadDesktopScreen(LV_SCR_LOAD_ANIM_FADE_IN,
    //                                                    300, 0, false);
}

void BisApp::OnButtonClick() {
    if (isPhotoScreen) {
        if (ScreenStackManage::GetInstance().GetActiveScreenName() !=
            ScreenDef::SETTING_NAME) {
            lv_async_call(
                [](void*) {
                    ScreenStackManage::GetInstance().StartScreen(
                        ScreenDef::SETTING_NAME);
                },
                nullptr);
        }
    } else {
        Application::GetInstance().ToggleChatState();
    }
}

void BisApp::OnVolumeChange(bool isRight) {
    int8_t volume = BsConfig::GetInstance().GetVolume();
    if (isRight) {
        // 增加音量
        volume++;
    } else {
        // 减少音量
        volume--;
    }
    // 限制音量范围
    if (volume < 0) {
        volume = 0;
    } else if (volume > 100) {
        volume = 100;
    }
    BsConfig::GetInstance().SetVolume(volume);
    lv_async_custom(
        [volume](void*) {
            VolumeControl::GetInstance().SetVolume(volume);
            VolumeControl::GetInstance().Show();
        },
        nullptr);
}

void BisApp::RunSensorTask() {
    if (hw_timer != nullptr) {
        // 启动定时器
        esp_timer_start_periodic(hw_timer, 3 * 1000 * 1000);
    }
}

XiaozhiScreen::XiaozhiScreen(lv_obj_t* parent) : WidgetBase(parent) {
    widget = parent;
}