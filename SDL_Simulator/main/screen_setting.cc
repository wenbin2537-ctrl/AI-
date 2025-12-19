#include "screen_setting.h"
#include "widget_theme.h"
#include "widget_util.h"

ScreenSetting::ScreenSetting(lv_obj_t* parent) : WidgetBase(parent) {
    int32_t size_header_h = 32;
    int32_t size_menu_w = 150;

    widget = parent;
    lv_obj_set_flag(widget, LV_OBJ_FLAG_SCROLLABLE, false);
    lv_obj_set_size(widget, LV_HOR_RES, LV_VER_RES);
    lv_obj_set_style_bg_color(widget, lv_color_hex(0xE5E5E5), 0);

    lv_obj_t* header = lv_obj_create(widget);
    lv_obj_set_style_radius(header, 0, 0);
    lv_obj_set_style_border_width(header, 1, 0);
    lv_obj_set_style_border_side(header, LV_BORDER_SIDE_BOTTOM, 0);
    lv_obj_set_style_border_color(header, lv_color_hex(0xF0F0F0), 0);
    lv_obj_set_flag(header, LV_OBJ_FLAG_SCROLLABLE, false);
    lv_obj_set_size(header, LV_HOR_RES, size_header_h);
    lv_obj_set_style_bg_color(header, lv_color_white(), 0);
    lv_obj_set_style_pad_left(header, 10, 0);

    lv_obj_t* header_icon = lv_image_create(header);
    lv_image_set_src(header_icon, "F:/icon_setting.bin");
    lv_obj_align(header_icon, LV_ALIGN_LEFT_MID, 0, 0);
    lv_obj_t* label = lv_label_create(header);
    lv_label_set_text(label, "设置");
    lv_obj_set_style_text_color(label, lv_color_hex(0x808080), 0);
    lv_obj_set_style_text_font(label, &FontMiddle, 0);
    lv_obj_align_to(label, header_icon, LV_ALIGN_OUT_RIGHT_MID, 4, 0);

    lv_obj_t* rect = lv_obj_create(header);
    lv_obj_set_style_radius(rect, 0, 0);
    lv_obj_set_style_border_width(rect, 0, 0);
    lv_obj_set_size(rect, 1.5, 16);
    lv_obj_set_style_bg_color(rect, lv_color_hex(0xCCCCCC), 0);
    lv_obj_set_align(rect, LV_ALIGN_RIGHT_MID);
    lv_obj_align_to(rect, label, LV_ALIGN_OUT_RIGHT_MID, 100, 0);

    label_header_title = lv_label_create(header);
    lv_obj_set_style_text_color(label_header_title, lv_color_hex(0x808080), 0);
    lv_obj_set_style_text_font(label_header_title, &FontMiddle, 0);
    lv_obj_align_to(label_header_title, rect, LV_ALIGN_OUT_RIGHT_MID, 5.5, 0);

    // 菜单
    lv_obj_t* menu = lv_obj_create(widget);
    lv_obj_set_style_radius(menu, 0, 0);
    lv_obj_set_flag(menu, LV_OBJ_FLAG_SCROLLABLE, false);
    lv_obj_set_size(menu, size_menu_w, LV_VER_RES);
    lv_obj_set_style_border_width(menu, 1, 0);
    lv_obj_set_style_border_color(menu, lv_color_hex(0xF0F0F0), 0);
    lv_obj_set_style_border_side(menu, LV_BORDER_SIDE_RIGHT, 0);
    lv_obj_set_style_bg_opa(menu, LV_OPA_TRANSP, 0);
    lv_obj_align_to(menu, header, LV_ALIGN_OUT_BOTTOM_LEFT, 0, 0);
    lv_obj_set_layout(menu, LV_LAYOUT_FLEX);
    lv_obj_set_flex_flow(menu, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(menu, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START,
                          LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_row(menu, 0, 0);
    lv_obj_set_style_pad_all(menu, 0, 0);
    lv_obj_set_style_pad_column(menu, 0, 0);

    menu_arr_.emplace_back(std::make_unique<MenuItem>(
        menu, "F:/icon_wifi.bin", "网络设置", false, [this]() {
            if (page_info_ != nullptr) {
                page_info_ = nullptr;
            }
            lv_label_set_text(label_header_title, "网络设置");
            lv_obj_clean(container_page_);
            page_info_ =
                std::make_unique<_ScreenSettingNetWorkInfo>(container_page_);
        }));
    menu_arr_.emplace_back(std::make_unique<MenuItem>(
        menu, "F:/icon_style.bin", "桌面样式", false, [this]() {
            if (page_info_ != nullptr) {
                page_info_ = nullptr;
            }
            lv_label_set_text(label_header_title, "桌面样式");
            lv_obj_clean(container_page_);
            page_info_ =
                std::make_unique<_ScreenSettingDesktopStyle>(container_page_);
        }));
    menu_arr_.emplace_back(std::make_unique<MenuItem>(
        menu, "F:/icon_customize.bin", "个性化", false, [this]() {
            if (page_info_ != nullptr) {
                page_info_ = nullptr;
            }
            lv_label_set_text(label_header_title, "个性化");
            lv_obj_clean(container_page_);
            page_info_ =
                std::make_unique<_ScreenSettingCustomize>(container_page_);
        }));
    menu_arr_.emplace_back(std::make_unique<MenuItem>(
        menu, "F:/icon_back.bin", "退出设置", true, [this]() {
            page_info_ = nullptr;
            ScreenStackManage::GetInstance().LoadDesktopScreen();
        }));
    menu_arr_.emplace_back(std::make_unique<MenuItem>(
        menu, "F:/icon_power_off.bin", "关机", true, []() {
            lv_obj_t* mbox1 = lv_msgbox_create(NULL);
            lv_obj_t* content = lv_msgbox_add_text(mbox1, "正在关机中...");
            lv_obj_set_style_text_font(content, &FontMiddle, 0);
            lv_obj_set_style_text_color(content, lv_color_hex(0x808080), 0);
            lv_obj_set_style_pad_all(lv_msgbox_get_content(mbox1), 15, 0);
            lv_obj_set_style_radius(mbox1, 5, 0);

            BsConfig::GetInstance().NotifyPowerOff();
        }));

    for (auto& item : menu_arr_) {
        menu_group_.AddMenuItem(item.get());
    }

    container_page_ = lv_obj_create(widget);
    lv_obj_remove_style_all(container_page_);
    lv_obj_set_flag(container_page_, LV_OBJ_FLAG_SCROLLABLE, true);
    lv_obj_set_style_bg_opa(container_page_, LV_OPA_TRANSP, 0);
    // 固定内容容器尺寸与位置，避免依赖布局时序
    lv_obj_set_size(container_page_, LV_HOR_RES - size_menu_w,
                    LV_VER_RES - size_header_h);
    lv_obj_set_pos(container_page_, size_menu_w, size_header_h);

    // 强制布局更新，确保后续子项读取到正确宽度
    lv_obj_update_layout(container_page_);

    menu_arr_.front().get()->_OnClickCallback();
}
ScreenSetting::~ScreenSetting() {
    menu_arr_.clear();
    menu_arr_.shrink_to_fit();
    page_info_ = nullptr;
    LV_LOG_INFO("-----ScreenSetting::~ScreenSetting");
}

void ScreenSetting::SetVal(int type, void* params) {}

static lv_obj_t* create_page_root(lv_obj_t* parent) {
    lv_obj_t* widget = lv_obj_create(parent);
    lv_obj_set_flag(widget, LV_OBJ_FLAG_SCROLLABLE, true);
    lv_obj_set_size(widget, LV_PCT(100), LV_SIZE_CONTENT);
    lv_obj_set_style_bg_opa(widget, LV_OPA_TRANSP, 0);
    lv_obj_set_layout(widget, LV_LAYOUT_FLEX);
    lv_obj_set_flex_flow(widget, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(widget, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START,
                          LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_row(widget, 5, 0);
    lv_obj_set_style_pad_all(widget, 8, 0);
    return widget;
}

// 桌面样式
_ScreenSettingDesktopStyle::_ScreenSettingDesktopStyle(lv_obj_t* parent)
    : WidgetBase(parent) {
    int32_t width = lv_obj_get_width(parent);
    widget = create_page_root(parent);

    // 初始化单选组
    auto& bsConfig = BsConfig::GetInstance();
    int desktop_style = bsConfig.GetIntValue(BS_CONFIG_KEY_DESKTOP_STYLE);

    // 单选组
    for (auto& item : desktop_style_type_map) {
        radio_arr_.emplace_back(std::make_unique<WidgetItemRow>(
            widget, WidgetItemRow::ItemType::kRadio, width - 30, 30));
        auto* radio = radio_arr_.back().get();
        radio->SetTitleText(item.key);
        radio_map_.emplace(radio, item.val);
        radio_group_.AddRadio(radio);
        if (item.val == desktop_style) {
            radio_group_.SetSelectedRadio(radio);
        }
    }

    radio_group_.SetRadioGroupCallback([this](WidgetItemRow* radio) {
        int val = radio_map_.at(radio);
        BsConfig::GetInstance().SetIntValue(BS_CONFIG_KEY_DESKTOP_STYLE, val);
    });
}
_ScreenSettingDesktopStyle::~_ScreenSettingDesktopStyle() {
    radio_map_.clear();
    radio_arr_.clear();
    radio_arr_.shrink_to_fit();
    // lv_obj_del(widget);
    LV_LOG_INFO("----->>>> ~_ScreenSettingDesktopStyle");
}
void _ScreenSettingDesktopStyle::SetVal(int type, void* params) {}

// 网络设置
_ScreenSettingNetWorkInfo::_ScreenSettingNetWorkInfo(lv_obj_t* parent)
    : WidgetBase(parent) {
    int32_t width = lv_obj_get_width(parent);
    widget = create_page_root(parent);

    LV_LOG_INFO("----->>>> _ScreenSettingNetWorkInfo");
    auto& bsData = DataManager::GetInstance();
    wifi_info_vec_.emplace_back("已保存的WIFI",
                                bsData.GetNetworkInfo().wifiName);
    wifi_info_vec_.emplace_back(
        "Wifi连接状态",
        bsData.GetNetworkInfo().isWifiConnect ? "已连接" : "未连接");
    wifi_info_vec_.emplace_back(
        "MQTT连接状态",
        bsData.GetNetworkInfo().isMqttConnect ? "已连接" : "未连接");
    wifi_info_vec_.emplace_back("系统ID", bsData.GetNetworkInfo().systemId);

    for (auto& item : wifi_info_vec_) {
        items_.emplace_back(std::make_unique<WidgetItemRow>(
            widget, WidgetItemRow::ItemType::kTitleText, width - 30, 30));
        auto* info = items_.back().get();
        info->SetTitleText(item.first);
        info->SetContentText(item.second);
    }

    button_ = std::make_unique<WidgetItemRow>(
        widget, WidgetItemRow::ItemType::kButton, width - 30, 30);
    button_->SetTitleText("重置Wifi");
    button_->SetTitleColor(lv_color_hex(0xFF5733));
    button_->SetButtonCallback([this]() { 
        DataManager::GetInstance().ResetNetwork();
     });
}

_ScreenSettingNetWorkInfo::~_ScreenSettingNetWorkInfo() {
    wifi_info_vec_.clear();
    wifi_info_vec_.shrink_to_fit();
    items_.clear();
    items_.shrink_to_fit();
    button_ = nullptr;
    // lv_obj_del(widget);
    LV_LOG_INFO("----->>>> ~_ScreenSettingNetWorkInfo");
}

// 个性化设置
_ScreenSettingCustomize::_ScreenSettingCustomize(lv_obj_t* parent)
    : WidgetBase(parent) {
    int32_t width = lv_obj_get_width(parent);
    widget = create_page_root(parent);
    auto& bsConfig = BsConfig::GetInstance();

    item_rotate_ = std::make_unique<WidgetItemRow>(
        widget, WidgetItemRow::ItemType::kNormalText, width - 30, 30);
    item_rotate_->SetTitleText("轮播设定");

    switch_rotate_ = std::make_unique<WidgetItemRow>(
        widget, WidgetItemRow::ItemType::kSwitch, width - 30, 30);
    switch_rotate_->SetTitleText("自动轮播");
    switch_rotate_->SetSwitchCallback([this](bool state) {
        BsConfig::GetInstance().SetIntValue(BS_CONFIG_KEY_ROTATE_AUTO, state);
    });
    switch_rotate_->SetSwitchState(
        bsConfig.GetIntValue(BS_CONFIG_KEY_ROTATE_AUTO));

    number_rotate_delay_ = std::make_unique<WidgetItemRow>(
        widget, WidgetItemRow::ItemType::kCustom, width - 30, 30);
    number_rotate_delay_->SetTitleText("轮播间隔/秒");

    auto container = lv_obj_create(number_rotate_delay_->GetWidget());
    lv_obj_remove_style_all(container);
    lv_obj_set_layout(container, LV_LAYOUT_FLEX);
    lv_obj_set_flex_flow(container, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(container, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER,
                          LV_FLEX_ALIGN_CENTER);
    lv_obj_set_size(container, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_set_style_pad_column(container, 8, 0);
    lv_obj_t* btn_p = lv_button_create(container);
    lv_obj_t* number_labell = lv_label_create(container);
    rotate_delay_ = bsConfig.GetIntValue(BS_CONFIG_KEY_ROTATE_AUTO_DELAY);
    lv_obj_set_user_data(number_labell, &rotate_delay_);
    lv_label_set_text_fmt(number_labell, "%d", rotate_delay_);

    int btn_w = 16;
    int btn_h = 16;
    lv_obj_set_size(btn_p, btn_w, btn_h);
    lv_obj_set_style_radius(btn_p, 2, 0);  // 取消圆形
    lv_obj_remove_style(btn_p, nullptr, LV_STATE_PRESSED);
    lv_obj_set_style_bg_color(btn_p, lv_color_hex(0x43CF7C), LV_STATE_PRESSED);
    lv_obj_set_style_bg_image_src(btn_p, LV_SYMBOL_PLUS, 0);
    lv_obj_add_event_cb(
        btn_p,
        [](lv_event_t* e) {
            lv_event_code_t code = lv_event_get_code(e);
            if (code == LV_EVENT_CLICKED) {
                lv_obj_t* number_labell = (lv_obj_t*)lv_event_get_user_data(e);
                int* delay = (int*)lv_obj_get_user_data(number_labell);
                if (*delay < 60) {
                    (*delay)++;
                }
                lv_label_set_text_fmt(number_labell, "%d", *delay);
                BsConfig::GetInstance().SetIntValue(
                    BS_CONFIG_KEY_ROTATE_AUTO_DELAY, *delay);
            }
        },
        LV_EVENT_CLICKED, number_labell);
    // 设置字体
    lv_obj_set_style_text_font(number_labell, &FontSmall, 0);

    lv_obj_t* btn_n = lv_button_create(container);
    lv_obj_set_size(btn_n, btn_w, btn_h);
    lv_obj_set_style_radius(btn_n, 2, 0);  // 取消圆形
    lv_obj_remove_style(btn_n, nullptr, LV_STATE_PRESSED);
    lv_obj_set_style_bg_color(btn_n, COLOR_BEGONIA, LV_STATE_PRESSED);
    lv_obj_set_style_bg_image_src(btn_n, LV_SYMBOL_MINUS, 0);
    lv_obj_add_event_cb(
        btn_n,
        [](lv_event_t* e) {
            lv_event_code_t code = lv_event_get_code(e);
            if (code == LV_EVENT_CLICKED) {
                lv_obj_t* number_labell = (lv_obj_t*)lv_event_get_user_data(e);
                int* delay = (int*)lv_obj_get_user_data(number_labell);
                if (*delay > 1) {
                    (*delay)--;
                }
                lv_label_set_text_fmt(number_labell, "%d", *delay);
                BsConfig::GetInstance().SetIntValue(
                    BS_CONFIG_KEY_ROTATE_AUTO_DELAY, *delay);
            }
        },
        LV_EVENT_CLICKED, number_labell);

    item_xiaozhi_ = std::make_unique<WidgetItemRow>(
        widget, WidgetItemRow::ItemType::kNormalText, width - 30, 30);
    item_xiaozhi_->SetTitleText("小智AI");
    switch_auto_xiaozhi_ = std::make_unique<WidgetItemRow>(
        widget, WidgetItemRow::ItemType::kSwitch, width - 30, 30);
    switch_auto_xiaozhi_->SetTitleText("唤醒切换小智界面");
    switch_auto_xiaozhi_->SetSwitchCallback([this](bool state) {
        BsConfig::GetInstance().SetIntValue(BS_CONFIG_KEY_XIAOZHI_UI_AUTO,
                                            state);
    });
    switch_auto_xiaozhi_->SetSwitchState(
        bsConfig.GetIntValue(BS_CONFIG_KEY_XIAOZHI_UI_AUTO));
}

_ScreenSettingCustomize::~_ScreenSettingCustomize() {
    switch_rotate_ = nullptr;
    switch_auto_xiaozhi_ = nullptr;
    number_rotate_delay_ = nullptr;
    item_rotate_ = nullptr;
    item_xiaozhi_ = nullptr;
    // lv_obj_del(widget);
    LV_LOG_INFO("----->>>> ~_ScreenSettingCustomize");
}
