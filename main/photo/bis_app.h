#ifndef BIS_APP_H_
#define BIS_APP_H_

#include <lvgl.h>
#include "bis_network_mqtt.h"
#include "bis_hw.h"
#include "esp_timer.h"
#include "widget_base.h"
#include <memory>
#include <functional>
#include <mutex>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

class XiaozhiScreen: public WidgetBase {
   public:
    XiaozhiScreen(lv_obj_t* parent);
    ~XiaozhiScreen() = default;

    void SetVal(int type, void* params) override {}
};

typedef std::function<void()> AsyncTaskFun;

class BisApp {
   public:
    BisApp();
    ~BisApp();

    static BisApp& GetInstance() {
        static BisApp instance;
        return instance;
    }

    void StartUI();
    void RunSensorTask();
    void SendTestMessage(std::string msg);

    void OnButtonClick();
    void OnVolumeChange(bool direction);

    BisNetworkMqtt& GetNetworkMqtt() { return network_mqtt_; }

    void AddAsyncTask(AsyncTaskFun task);


   private:
    BisNetworkMqtt network_mqtt_;
    std::shared_ptr<XiaozhiScreen> xaozhi_screen = nullptr;
    bool isPhotoScreen = false;

    esp_timer_handle_t hw_timer = nullptr;
    battery_info_t battery_info_ = {0};
    env_info_t env_info_ = {0};

    std::mutex async_task_mutex_;
    std::vector<AsyncTaskFun> async_tasks_;
    EventGroupHandle_t event_group_ = nullptr;
    TaskHandle_t async_task_handle_ = nullptr;

    void InitConfig();
    void InitPage();
    void InitAsyncTask();
    void _AsyncLooper();
};

#endif