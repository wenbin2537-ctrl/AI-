#include "screen_main_style1.h"
#include <sstream>
#include "bs_data.h"
#include "widget_theme.h"
#include "widget_util.h"


ScreenMainStyle1::ScreenMainStyle1(lv_obj_t* parent) : ScreenBase(parent) {
    Init();
    // 初始化要显示的数据
    auto& dm = DataManager::GetInstance();
    setHeaderDatetime();
    wether_ = &dm.GetWeatherData();
    battery_ = &dm.GetBatteryInfo();
    env_ = &dm.GetEnvironmentInfo();
    setScrollText(*wether_, *battery_, *env_);

    // 初始化timer
    timer = lv_timer_create(
        [](lv_timer_t* t) {
            ScreenMainStyle1* self =
                static_cast<ScreenMainStyle1*>(lv_timer_get_user_data(t));
            if (!self)
                return;
            static uint8_t in_count1 = 0, in_count2 = 0;
            in_count1++;
            in_count2++;
            auto& dm = DataManager::GetInstance();
            if (in_count1 >= 3) {
                // 1.5 秒更新电池信息
                auto& bt = dm.GetBatteryInfo();
                self->header->SetBattery(bt.percent);
                self->header->SetChangeStatus(bt.status);
                self->battery_ = &bt;
                in_count1 = 0;
            }
            if (in_count2 >= 10) {
                // 5秒更新一次环境信息
                self->env_ = &dm.GetEnvironmentInfo();
                in_count2 = 0;
            }
            self->setHeaderDatetime();
            self->setScrollText(*self->wether_, *self->battery_, *self->env_);
        },
        500, this);
}

void ScreenMainStyle1::createHeader() {
    header = std::make_unique<WidgetHeader>(parent);
}

void ScreenMainStyle1::onEventForNoticeAndNoticeInt(
    const BusNotice* notice,
    const BusNoticeValueInt* noticeValueInt) {
    if (notice != nullptr) {
        if (notice->type == BS_EVENT_TYPE_NOTICE_WEATHER_UPDATE) {
            //天气更新事件,重新获取天气数据
            wether_ = &DataManager::GetInstance().GetWeatherData();
            setScrollText(*wether_, *battery_, *env_);
        }
    }
}

ScreenMainStyle1::~ScreenMainStyle1() {
    if (!lv_is_initialized()) {
        LV_LOG_INFO("LVGL已经被销毁");
        return;
    }
    lv_timer_delete(timer);

    LV_LOG_INFO("~~~ScreenMainStyle1");
}

void ScreenMainStyle1::setScrollText(const msg_wather_t& weatherData,
                                     const msg_battery_t& batteryData,
                                     const msg_environment_t& env) {
    std::ostringstream oss;
    oss.setf(std::ios::fixed);
    oss.precision(1);
    oss << " > " << weatherData.province << weatherData.city
        << " 今日天气: " << weatherData.weather
        << ",气温: " << weatherData.temperature << ",湿度: " << env.humidity
        << ",风力: " << weatherData.winddirection;

    oss << " | 室内温度: " << env.temperature << ",湿度: " << env.humidity;
    if (env.humidity > 80) {
        oss << " [湿度过高]";
    }
    oss << " | ";
    header->SetScrollText(oss.str());
}

void ScreenMainStyle1::setHeaderDatetime() {
    auto tm = DataManager::GetInstance().GetCurrentDatetime();
    std::ostringstream os;
    os << tm.tm_year + 1900 << "-" << tm.tm_mon + 1 << "-" << tm.tm_mday << " "
       << wday_cn[tm.tm_wday] << " " << tm.tm_hour << ":" << tm.tm_min;
    header->SetDatetime(os.str());
}