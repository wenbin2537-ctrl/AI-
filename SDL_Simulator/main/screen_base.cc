#include "screen_base.h"
#include "bs_data.h"

ScreenBase::ScreenBase(lv_obj_t* parent) : WidgetBase(parent) {
    widget = parent;
}

ScreenBase::~ScreenBase() {
    AppBus().unsubscribe(notice_);
    AppBus().unsubscribe(notice_value_int_);
    gallery_widget = nullptr;
    progress_dialog = nullptr;
    if (!lv_is_initialized()) {
        LV_LOG_INFO("LVGL已经被销毁");
        return;
    }
    gallery_widget = nullptr;
    progress_dialog = nullptr;
    if (banner_auto_timer) {
        lv_timer_del(banner_auto_timer);
        banner_auto_timer = nullptr;
    }
    LV_LOG_INFO("销毁ScreenBase");
}

void ScreenBase::Init() {
    createHeader();
    createScreenWidget();

    gallery_widget =
        std::make_unique<GalleryWidget>(parent, [](lv_obj_t* parent) {
            lv_obj_t* label = lv_label_create(parent);
            lv_label_set_text(label, "没有图片可以展示,请至小程序上传~~");
            lv_obj_set_style_text_font(label, &FontMiddle, 0);
            lv_obj_center(label);
            return label;
        });
    gallery_widget->AttachGalleryManager(&GalleryManager::GetInstance());
    gallery_widget->RebuildGallery();

    lv_obj_move_background(gallery_widget->GetWidget());

    // 注册观察者回调
    notice_ = AppBus().subscribe<BusNotice>(
        [this](const BusNotice& notice) {
            OnCallbackEventForNoticeAndNoticeInt(&notice, nullptr);
        },
        ThreadAffinity::MainThread);

    notice_value_int_ = AppBus().subscribe<BusNoticeValueInt>(
        [this](const BusNoticeValueInt& notice) {
            OnCallbackEventForNoticeAndNoticeInt(nullptr, &notice);
        },
        ThreadAffinity::MainThread);

    if (BsConfig::GetInstance().GetIntValue(BS_CONFIG_KEY_ROTATE_AUTO)) {
        // 自动轮播的时间间隔，单位秒
        int delay = BsConfig::GetInstance().GetIntValue(
            BS_CONFIG_KEY_ROTATE_AUTO_DELAY);
        delay = delay * 1000;
        if (delay < 500) {
            delay = 3000;
        }
        banner_auto_timer = lv_timer_create(
            [](lv_timer_t* timer) {
                ScreenBase* screen = (ScreenBase*)lv_timer_get_user_data(timer);
                if (screen && screen->gallery_widget) {
                    screen->gallery_widget->NavigateNext();
                }
            },
            delay, this);
    }
}

void ScreenBase::OnCallbackEventForNoticeAndNoticeInt(
    const BusNotice* notice,
    const BusNoticeValueInt* noticeValueInt) {
    if (noticeValueInt != nullptr) {
        if (noticeValueInt->type == BS_EVENT_TYPE_POINTER_PICTURE_UPDATE_ING) {
            if (progress_dialog) {
                progress_dialog->SetProgress(noticeValueInt->value);
            }
        }
    }
    if (notice != nullptr) {
        int notice_type = notice->type;
        if (notice_type == BS_EVENT_TYPE_NOTICE_PICTURE_UPDATE_END) {
            progress_dialog = nullptr;
            GalleryManager::GetInstance().RefreshConfigCache();
            gallery_widget->RebuildGallery();
        } else if (notice_type == BS_EVENT_TYPE_NOTICE_PICTURE_UPDATE_START) {
            progress_dialog = std::make_unique<ProgressDialog>(nullptr);
            progress_dialog->SetMessage("照片同步中...", &FontMiddle);
        }
    }
    onEventForNoticeAndNoticeInt(notice, noticeValueInt);
}
