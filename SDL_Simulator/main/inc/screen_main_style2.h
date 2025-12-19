#ifndef MAIN_SCREEN2_H
#define MAIN_SCREEN2_H

#include <vector>
#include "screen_base.h"

class ScreenMainStyle2 : public ScreenBase {
   public:
    ScreenMainStyle2(lv_obj_t* parent);
    ~ScreenMainStyle2();

    // 禁止拷贝构造函数和赋值运算符
    ScreenMainStyle2(const ScreenMainStyle2&) = delete;
    ScreenMainStyle2& operator=(const ScreenMainStyle2&) = delete;

    void SetVal(int type, void* params) override {};

    void createHeader() override;

    void createScreenWidget() override;

    void onEventForNoticeAndNoticeInt(
        const BusNotice* notice,
        const BusNoticeValueInt* noticeValueInt) override;

   private:
    lv_timer_t* timer = nullptr;
    msg_wather_t* wether_ = nullptr;
    msg_battery_t* battery_ = nullptr;
    msg_environment_t* env_ = nullptr;
    msg_word_day_t* word_day_ = nullptr;

    std::unique_ptr<StrokeLabel> label_date = nullptr;
    std::unique_ptr<StrokeLabel> label_time = nullptr;
    lv_obj_t* icon_weather = nullptr;
    std::unique_ptr<StrokeLabel> label_weather_info = nullptr;
    std::unique_ptr<StrokeLabel> label_env_info = nullptr;
    std::unique_ptr<StrokeLabel> label_word_day_ = nullptr;

    void UpdateScrollText();
    void UpdateDate();
    void UpdateWeather();
    void UpdateWordDay();
    void UpdateEnvironment();
};

#endif
