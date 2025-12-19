#ifndef SCREEN_BASE_H
#define SCREEN_BASE_H

#include <lvgl.h>
#include <memory>
#include <string>
#include "image_bin_manage.h"
#include "widget_base.h"
#include "widget_theme.h"
#include "widget_util.h"

class ScreenBase : public WidgetBase {
   public:
    ScreenBase(lv_obj_t* parent);
    ~ScreenBase();

    void Init();

    virtual void SetVal(int type, void* params) = 0;

    virtual void createHeader() = 0;

    virtual void createScreenWidget() = 0;

    virtual void onEventForNoticeAndNoticeInt(
        const BusNotice* notice,
        const BusNoticeValueInt* noticeValueInt) = 0;

   protected:
    std::unique_ptr<WidgetHeader> header;
    std::unique_ptr<GalleryWidget> gallery_widget = nullptr;
    std::unique_ptr<ProgressDialog> progress_dialog = nullptr;
    lv_timer_t* banner_auto_timer = nullptr;

   private:
    EventBus::Subscription notice_;
    EventBus::Subscription notice_value_int_;

    void OnCallbackEventForNoticeAndNoticeInt(
        const BusNotice* notice,
        const BusNoticeValueInt* noticeValueInt);
};

#endif