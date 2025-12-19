#ifndef SCREEN_SETTING_H
#define SCREEN_SETTING_H

#include <lvgl.h>
#include <cstdint>
#include <map>
#include <memory>
#include <string>
#include <vector>
#include "bs_config.h"
#include "widget_base.h"
#include "widget_item_row.h"

class ScreenSetting : public WidgetBase {
   public:
    ScreenSetting(lv_obj_t* parent);
    ~ScreenSetting();

    // 禁止拷贝构造函数和赋值运算符
    ScreenSetting(const ScreenSetting&) = delete;
    ScreenSetting& operator=(const ScreenSetting&) = delete;

    void SetVal(int type, void* params) override;

   private:
    lv_obj_t* label_header_title;
    std::vector<std::unique_ptr<MenuItem>> menu_arr_;
    MenuGroup menu_group_;

    lv_obj_t* container_page_;
    std::unique_ptr<WidgetBase> page_info_ = nullptr;
};

class _ScreenSettingDesktopStyle : public WidgetBase {
   public:
    _ScreenSettingDesktopStyle(lv_obj_t* parent);
    ~_ScreenSettingDesktopStyle();
    // 禁止拷贝构造函数和赋值运算符
    _ScreenSettingDesktopStyle(const _ScreenSettingDesktopStyle&) = delete;
    _ScreenSettingDesktopStyle& operator=(const _ScreenSettingDesktopStyle&) = delete;

    void SetVal(int type, void* params) override;

   private:
    WidgetItemRowRadioGroup radio_group_;
    std::vector<std::unique_ptr<WidgetItemRow>> radio_arr_;
    std::map<WidgetItemRow*, int> radio_map_;
};

class _ScreenSettingNetWorkInfo : public WidgetBase {
   public:
    _ScreenSettingNetWorkInfo(lv_obj_t* parent);
    ~_ScreenSettingNetWorkInfo();
    // 禁止拷贝构造函数和赋值运算符
    _ScreenSettingNetWorkInfo(const _ScreenSettingNetWorkInfo&) = delete;
    _ScreenSettingNetWorkInfo& operator=(const _ScreenSettingNetWorkInfo&) =
        delete;

    void SetVal(int type, void* params) override {}

   private:
    std::vector<std::unique_ptr<WidgetItemRow>> items_;
    std::vector<std::pair<std::string, std::string>> wifi_info_vec_;
    std::unique_ptr<WidgetItemRow> button_ = nullptr;
};

class _ScreenSettingCustomize : public WidgetBase {
   public:
    _ScreenSettingCustomize(lv_obj_t* parent);
    ~_ScreenSettingCustomize();
    // 禁止拷贝构造函数和赋值运算符
    _ScreenSettingCustomize(const _ScreenSettingCustomize&) = delete;
    _ScreenSettingCustomize& operator=(const _ScreenSettingCustomize&) = delete;

    void SetVal(int type, void* params) override {}

   private:
    std::unique_ptr<WidgetItemRow> switch_rotate_ = nullptr;
    std::unique_ptr<WidgetItemRow> number_rotate_delay_ = nullptr;
    std::unique_ptr<WidgetItemRow> switch_auto_xiaozhi_ = nullptr;

     std::unique_ptr<WidgetItemRow> item_rotate_ = nullptr;
     std::unique_ptr<WidgetItemRow> item_xiaozhi_ = nullptr;

     int rotate_delay_ = 1;
};

#endif