#include "screen_main_style2.h"
#include <iomanip>
#include <sstream>
#include "bs_data.h"

ScreenMainStyle2::ScreenMainStyle2(lv_obj_t* parent) : ScreenBase(parent) {
    Init();

    // 初始化要显示的数据
    auto& dm = DataManager::GetInstance();
    wether_ = &dm.GetWeatherData();
    battery_ = &dm.GetBatteryInfo();
    env_ = &dm.GetEnvironmentInfo();
    word_day_ = &dm.GetWordEveryDay();

    UpdateDate();
    UpdateWeather();
    UpdateWordDay();
    UpdateEnvironment();
    UpdateScrollText();

    // 初始化timer
    timer = lv_timer_create(
        [](lv_timer_t* t) {
            ScreenMainStyle2* self =
                static_cast<ScreenMainStyle2*>(lv_timer_get_user_data(t));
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
                self->UpdateEnvironment();
            }
            self->UpdateDate();
        },
        500, this);
}

void ScreenMainStyle2::createHeader() {
    header = std::make_unique<WidgetHeader>(parent, false);
}

ScreenMainStyle2::~ScreenMainStyle2() {
    if (!lv_is_initialized()) {
        LV_LOG_INFO("LVGL已经被销毁");
        return;
    }

    lv_timer_delete(timer);

    LV_LOG_INFO("~~~ScreenMainStyle2");
}

void ScreenMainStyle2::createScreenWidget() {
    lv_color_t text_color = lv_color_white();
    lv_color_t stroke_color = lv_color_black();
    uint8_t stroke_width = 1;

    lv_obj_remove_flag(parent, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_t* root = lv_obj_create(parent);
    lv_obj_remove_style_all(root);
    lv_obj_remove_flag(root, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_size(root, LV_PCT(100), LV_PCT(100));
    lv_obj_set_layout(root, LV_LAYOUT_FLEX);
    lv_obj_set_style_flex_flow(root, LV_FLEX_FLOW_COLUMN, 0);
    lv_obj_set_flex_align(root, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START,
                          LV_FLEX_ALIGN_START);
    lv_obj_align_to(root, header->GetWidget(), LV_ALIGN_OUT_BOTTOM_LEFT, 0, 0);
    lv_obj_set_style_pad_left(root, 18, 0);

    label_date = std::make_unique<StrokeLabel>(root, &FontMiddle, text_color,
                                               stroke_color, stroke_width);
    lv_obj_set_style_text_font(label_date->GetLabel(), &FontMiddle, 0);
    lv_obj_set_style_margin_top(label_date->GetLabel(), 11, 0);

    label_time = std::make_unique<StrokeLabel>(root, &FontBig, text_color,
                                               stroke_color, stroke_width);
    lv_obj_set_style_text_font(label_time->GetLabel(), &FontBig, 0);
    lv_obj_set_style_margin_top(label_time->GetLabel(), 10, 0);

    lv_obj_t* contain_weather = lv_obj_create(root);
    lv_obj_remove_style_all(contain_weather);
    lv_obj_remove_flag(contain_weather, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_size(contain_weather, LV_PCT(50), LV_SIZE_CONTENT);
    lv_obj_set_style_flex_flow(contain_weather, LV_FLEX_FLOW_ROW, 0);
    lv_obj_set_flex_align(contain_weather, LV_FLEX_ALIGN_START,
                          LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_margin_top(contain_weather, 10, 0);

    icon_weather = lv_img_create(contain_weather);
    label_weather_info = std::make_unique<StrokeLabel>(
        contain_weather, &FontMiddle, text_color, stroke_color, stroke_width);
    lv_obj_set_style_text_font(label_weather_info->GetLabel(), &FontMiddle, 0);
    lv_obj_set_style_margin_left(label_weather_info->GetLabel(), 5, 0);

    label_env_info = std::make_unique<StrokeLabel>(
        root, &FontMiddle, text_color, stroke_color, stroke_width);
    lv_obj_set_style_text_font(label_env_info->GetLabel(), &FontMiddle, 0);
    lv_obj_set_style_margin_top(label_env_info->GetLabel(), 8, 0);

    // 使用 Canvas 渲染带描边的“每日一词”文本
    label_word_day_ = std::make_unique<StrokeLabel>(
        root, &FontMiddle, text_color, stroke_color, stroke_width);
    lv_obj_set_style_margin_top(label_word_day_->GetLabel(), 18, 0);

    auto space = lv_obj_create(root);
    lv_obj_remove_style_all(space);
    lv_obj_set_width(space, LV_PCT(50));
    lv_obj_set_flex_grow(space, 2);
}

/**
 * @brief 处理BUS事件
 *
 * @param notice
 * @param noticeValueInt
 */
void ScreenMainStyle2::onEventForNoticeAndNoticeInt(
    const BusNotice* notice,
    const BusNoticeValueInt* noticeValueInt) {
    if (notice != nullptr) {
        if (notice->type == BS_EVENT_TYPE_NOTICE_WEATHER_UPDATE) {
            // 天气更新事件,重新获取天气数据
            wether_ = &DataManager::GetInstance().GetWeatherData();
            UpdateWeather();
        } else if (notice->type == BS_EVENT_TYPE_NOTICE_MAXIM_UPDATE) {
            // 每日一词更新事件,重新获取数据
            word_day_ = &DataManager::GetInstance().GetWordEveryDay();
            UpdateWordDay();
        } else if (notice->type ==
                   BS_EVENT_TYPE_NOTICE_OFFLINE_MESSAGE_UPDATE) {
            // 留言更新事件,重新获取数据
            UpdateScrollText();
        }
    }
}

void ScreenMainStyle2::UpdateScrollText() {
    std::ostringstream oss;
    if (battery_ != nullptr && battery_->percent <= 20) {
        oss << "[电量低清充电] ";
    }

    auto& offline_msg = DataManager::GetInstance().GetOfflineMessage();
    if (!offline_msg.empty()) {
        oss << "留言: " << offline_msg << "";
    } else {
        oss << "[无留言]";
    }
    header->SetScrollText(oss.str());
}

void ScreenMainStyle2::UpdateDate() {
    auto tm = DataManager::GetInstance().GetCurrentDatetime();
    std::ostringstream os;
    os << tm.tm_year + 1900 << "年" << tm.tm_mon + 1 << "月" << tm.tm_mday
       << "日 " << wday_cn[tm.tm_wday];
    label_date->SetText(os.str());
    os.str("");
    // 需要在前面补0
    os << std::setw(2) << std::setfill('0') << tm.tm_hour << ":" << std::setw(2)
       << std::setfill('0') << tm.tm_min;
    label_time->SetText(os.str());
}

void ScreenMainStyle2::UpdateWeather() {
    auto icon_src =
        "F:/" + DataManager::GetInstance().WeatherIconFor(wether_->weather);
    lv_img_set_src(icon_weather, icon_src.c_str());

    std::ostringstream oss;
    oss.setf(std::ios::fixed);
    oss.precision(1);
    oss << wether_->city << " " << wether_->temperature << "度"
        << "\n"
        << "天气" << wether_->weather << "\n"
        << "湿度" << wether_->humidity << "%" << " 风力"
        << wether_->winddirection;
    label_weather_info->SetText(oss.str());
}

void ScreenMainStyle2::UpdateWordDay() {
    std::ostringstream oss;
    oss << word_day_->word << " <" << word_day_->tag << ">\n-"
        << word_day_->form;
    const std::string wrapped = WidgetUtil::wrapText(oss.str(), 20);
    label_word_day_->SetText(wrapped);
}

void ScreenMainStyle2::UpdateEnvironment() {
    std::ostringstream oss;
    oss.setf(std::ios::fixed);
    oss.precision(1);
    oss << "室内温度" << env_->temperature << "度" << " "
        << "湿度" << env_->humidity << "%";
    label_env_info->SetText(oss.str());
}
