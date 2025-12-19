#ifndef MAIN_SCREEN_H
#define MAIN_SCREEN_H

#include "screen_base.h"

class ScreenMainStyle1 : public ScreenBase {
   public:
    ScreenMainStyle1(lv_obj_t* parent);
    ~ScreenMainStyle1();

    // 禁止拷贝构造函数和赋值运算符
    ScreenMainStyle1(const ScreenMainStyle1&) = delete;
    ScreenMainStyle1& operator=(const ScreenMainStyle1&) = delete;

    void SetVal(int type, void* params) override {};

    void createHeader() override;

    void createScreenWidget() override {};

    void onEventForNoticeAndNoticeInt(
        const BusNotice* notice,
        const BusNoticeValueInt* noticeValueInt) override;

   private:
    lv_timer_t* timer = nullptr;
    msg_wather_t* wether_ = nullptr;
    msg_battery_t* battery_ = nullptr;
    msg_environment_t* env_ = nullptr;

    void setScrollText(const msg_wather_t& weatherData,
                       const msg_battery_t& batteryData,
                       const msg_environment_t& env);
    void setHeaderDatetime();
    void _ObserverCallback(const BusNotice* notice,
                           const BusNoticeValueInt* noticeValueInt);
};

#endif
