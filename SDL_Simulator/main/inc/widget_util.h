#ifndef WIDGET_UTIL_H_
#define WIDGET_UTIL_H_

#include <lvgl.h>
#include <functional>
#include <memory>
#include <vector>
#include <mutex>
#include "bs_data.h"
#include "screen_setting.h"
#include "widget_base.h"

namespace ScreenDef {
const std::string DESKTOP_1_NAME = "ScreenMainStyle1";
const std::string DESKTOP_2_NAME = "ScreenMainStyle2";
const std::string SETTING_NAME = "ScreenSetting";
};  // namespace ScreenDef

class WidgetUtil {
   public:
    static void MeasureLabelText(lv_obj_t* label,
                                 lv_coord_t* out_w,
                                 lv_coord_t* out_h);

    static lv_color_t ComputeGraphicInverseColor(const lv_img_dsc_t* desc,
                                                 int x,
                                                 int y,
                                                 int width,
                                                 int height);

    static std::string wrapText(const std::string& text, int maxWidth);

   private:
    WidgetUtil() = default;
    ~WidgetUtil() = default;

    static void rgb565_to_rgb888(uint16_t c565,
                                 uint8_t& r8,
                                 uint8_t& g8,
                                 uint8_t& b8);

    static bool sample_rgb565_at(const lv_img_dsc_t* desc,
                                 int px,
                                 int py,
                                 uint16_t* out565);
};

class StrokeLabel {
   public:
    StrokeLabel(lv_obj_t* parent,
                const std::string& text,
                const lv_font_t* font,
                lv_color_t color,
                lv_color_t stroke_color,
                int stroke_width);
    StrokeLabel(lv_obj_t* parent,
                const lv_font_t* font,
                lv_color_t color,
                lv_color_t stroke_color,
                int stroke_width);
    StrokeLabel(lv_obj_t* parent);
    StrokeLabel(lv_obj_t* parent, const lv_font_t* font);
    ~StrokeLabel();

    void SetText(const std::string& text);
    void SetFont(const lv_font_t* font);
    void SetColor(lv_color_t color);
    void SetStrokeColor(lv_color_t stroke_color);
    void SetStrokeWidth(int stroke_width);
    void DeleteLabel();
    lv_obj_t* GetLabel();

   private:
    lv_obj_t* canvas_ = nullptr;
    const lv_font_t* font_ = nullptr;
    lv_color_t color_ = lv_color_white();
    lv_color_t stroke_color_ = lv_color_black();
    int stroke_width_ = 1;
    std::vector<uint8_t> canvas_buf_;  // Canvas 缓冲区（ARGB8888）
};

class WidgetHeader : public WidgetBase {
   public:
    WidgetHeader(lv_obj_t* parent, bool show_datetime = true);
    ~WidgetHeader();

    void SetVal(int type, void* params) override;

    // 设置日期时间显示
    void SetDatetime(const std::string& datetime);
    // 设置标题文本
    void SetScrollText(const std::string& scroll_text);
    // 设置电池电量百分比（0-100）
    void SetBattery(int percent);
    // 设置是否处于充电状态
    void SetChangeStatus(bool is_changing);

   private:
    lv_obj_t* datetime_label;
    lv_obj_t* scroll_label;
    lv_obj_t* battery_label;
    lv_obj_t* battery_change_icon = nullptr;
    lv_obj_t* battery_bar_ = nullptr;
    lv_obj_t* battery_bar_point_ = nullptr;

    std::string scroll_text_;

    void createBatteryBar();
};

typedef std::function<std::shared_ptr<WidgetBase>(void)> ScreenFactory;

class ScreenStackManage {
   public:
    ScreenStackManage() = default;
    ~ScreenStackManage() = default;

    static ScreenStackManage& GetInstance() {
        static ScreenStackManage instance;
        return instance;
    }

    void RegisterScreenFactory(const std::string& screenName,
                               ScreenFactory factory);

    void UnregisterScreenFactory(const std::string& screenName);

    bool IsScreenRegister(const std::string& screenName);

    std::shared_ptr<WidgetBase> GetActiveScreen();
    const std::string& GetActiveScreenName();

    void StartScreen(const std::string& screenName,
                     lv_scr_load_anim_t anim = LV_SCR_LOAD_ANIM_NONE,
                     uint32_t time = 0,
                     uint32_t delay = 0,
                     bool auto_delete_prev = true);

    void DestroyScreen(const std::string& screenName,
                       lv_scr_load_anim_t anim = LV_SCR_LOAD_ANIM_NONE,
                       uint32_t time = 0,
                       uint32_t delay = 0);
    void DestroyScreen(std::shared_ptr<WidgetBase> screen,
                       lv_scr_load_anim_t anim = LV_SCR_LOAD_ANIM_NONE,
                       uint32_t time = 0,
                       uint32_t delay = 0);

    /**
     * 自动加载桌面屏幕
     */
    void LoadDesktopScreen(lv_scr_load_anim_t anim = LV_SCR_LOAD_ANIM_NONE,
                           uint32_t time = 0,
                           uint32_t delay = 0,
                           bool auto_delete_prev = true);

   private:
    struct Entry {
        std::string name;
        std::shared_ptr<WidgetBase> page = nullptr;
        lv_obj_t* root = nullptr;
        lv_group_t* group = nullptr;
    };
    std::vector<Entry> stack_;

    std::map<std::string, ScreenFactory> screen_factories_;
};

typedef std::function<lv_obj_t*(lv_obj_t* parent)> PlaceholderCreator;

class GalleryWidget : public WidgetBase {
   public:
    // Constructor with optional placeholder creator
    GalleryWidget(lv_obj_t* parent,
                  PlaceholderCreator placeholder_creator = nullptr);

    // Destructor
    ~GalleryWidget();

    // WidgetBase interface
    void SetVal(int type, void* params) override {}

    // Core API
    void AttachGalleryManager(GalleryManager* manager);
    void RebuildGallery();

    // Navigation control
    void NavigateToIndex(int index);
    void NavigateNext();
    void NavigatePrevious();

   private:
    // Core members
    GalleryManager* gm_ = nullptr;
    PlaceholderCreator placeholder_creator_;

    // UI components
    lv_obj_t* placeholder_obj_ = nullptr;
    lv_obj_t* left_obj = nullptr;
    lv_obj_t* right_obj = nullptr;
    lv_obj_t* center_obj = nullptr;
    lv_event_dsc_t* event_dsc_ = nullptr;
    lv_event_dsc_t* scroll_event_dsc_ = nullptr;

    bool scroll_direction = false;  // false: left, true: right
    bool is_update_view = true;
    int8_t trigger_scroll_count = 0;
    bool isAuto = false;

    bool _UpdateImageSrc();
    void _ToRightHandler();
    void _ToLeftHandler();
    void _UpdateTileView();

    void _OnChangeHandler(lv_event_t* e);
    
    struct SafeWrapper {
        std::mutex mutex;
        GalleryWidget* widget = nullptr;
    };
    std::shared_ptr<SafeWrapper> safe_wrapper_;
};

class ProgressDialog : public WidgetBase {
   public:
    ProgressDialog(lv_obj_t* parent);
    ~ProgressDialog();

    void SetProgress(int progress);
    void SetMessage(const std::string& message, const lv_font_t* font);
    void SetVal(int type, void* params) override {}

   private:
    lv_obj_t* progress_bar_ = nullptr;
    lv_obj_t* message_label_ = nullptr;
    lv_obj_t* content_ = nullptr;
};

class MessageCaption : public WidgetBase {
   public:
    MessageCaption(lv_obj_t* parent,
                   const std::string& message,
                   const lv_font_t* font);
    ~MessageCaption();

    void SetVal(int type, void* params) override {}

   private:
    lv_obj_t* content_ = nullptr;
    bool is_del = true;
};


class ReminderDialog: public WidgetBase {
   public:
    ReminderDialog(lv_obj_t* parent, const msg_remind_t& remind);

    void SetVal(int type, void* params) override {}

    void Dismiss();

   private:
    lv_obj_t* content_ = nullptr;
};

class VolumeControl {
   public:
    VolumeControl() = default;
    ~VolumeControl();

    static VolumeControl& GetInstance() {
        static VolumeControl instance;
        return instance;
    }

    void Show();

    void Hide();

    /**
     * @brief 设置音量
     * @param volume 音量值（0-100）
     */
    void SetVolume(int volume);

   private:
    lv_obj_t* number_ = nullptr;
    lv_obj_t* progress_bar_ = nullptr;
    lv_timer_t* volume_timer_ = nullptr;
    const lv_obj_class_t* cls = nullptr;
    int volume_ = 0;
};
#endif