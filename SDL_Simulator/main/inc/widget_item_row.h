#ifndef __WIDGET_ITEM_ROW_H__
#define __WIDGET_ITEM_ROW_H__

#include <lvgl.h>
#include <functional>
#include <memory>
#include <set>
#include <string>

class WidgetItemRow;
typedef std::function<void(WidgetItemRow* radio)> RadioGroupCallback;
typedef std::function<void(bool state)> SwitchCallback;
typedef std::function<void()> ButtonCallback;

class WidgetItemRowRadioGroup {
   public:
    WidgetItemRowRadioGroup() = default;
    ~WidgetItemRowRadioGroup() = default;

    /**
     * @brief 添加单选项
     *
     * @param item_row 单选项对象
     */
    void AddRadio(WidgetItemRow* item_row);

    WidgetItemRow* GetCurrentSelectedRadio();

    void SetSelectedRadio(WidgetItemRow* radio);

    /**
     * @brief 设置单选组回调函数
     *
     * @param callback 回调函数
     */
    void SetRadioGroupCallback(RadioGroupCallback callback) {
        radio_group_callback_ = std::move(callback);
    }

   private:
    std::set<WidgetItemRow*> radio_items_;
    RadioGroupCallback radio_group_callback_;
};

class WidgetItemRow {
   public:
    enum class ItemType {
        kNormalText,
        kTitleText,
        kSwitch,
        kRadio,
        kButton,
        kCustom,
    };

    WidgetItemRow(lv_obj_t* parent, ItemType type, int width, int height);
    ~WidgetItemRow();

    lv_obj_t* GetWidget();

    /**
     * @brief 设置标题文本
     *
     * @param title 标题文本
     */
    void SetTitleText(const std::string& title);

    /**
     * @brief 设置内容文本
     *
     * @param content 内容文本
     */
    void SetContentText(const std::string& content);

    void SetTitleColor(lv_color_t color);
    void SetContentColor(lv_color_t color);

    void _SetRadioState(bool state);
    void _SetRadioGroup(WidgetItemRowRadioGroup* radio_group);
    void _OnRadioStateChanged();

    /**
     * @brief 获取单选组开关状态
     *
     * @return true 开关状态为开
     * @return false 开关状态为关
     */
    bool GetRadioState();

    /**
     * @brief 设置开关状态
     *
     * @param state 开关状态
     */
    void SetSwitchState(bool state);

    /**
     * @brief 获取开关状态
     *
     * @return true 开关状态为开
     * @return false 开关状态为关
     */
    bool GetSwitchState();

    /**
     * @brief 设置开关回调函数
     *
     * @param callback 回调函数
     */
    void SetSwitchCallback(SwitchCallback callback);

    /**
     * @brief 设置按钮回调函数
     *
     * @param callback 回调函数
     */
    void SetButtonCallback(ButtonCallback callback);

   private:
    ItemType type_;
    lv_obj_t* parent_;
    lv_obj_t* widget_;
    lv_obj_t* left_label_;
    lv_obj_t* right_obj_;

    WidgetItemRowRadioGroup* radio_group_;
    bool radio_state_;

    bool switch_state_;
    SwitchCallback switch_callback_;

    ButtonCallback button_callback_;
};

typedef std::function<void(void)> MenuItemCallback;
class MenuGroup;
class MenuItem {
   public:
    MenuItem(lv_obj_t* parent,
             const char* icon,
             const std::string& title,
             bool isButton,
             MenuItemCallback callback);
    ~MenuItem() = default;

    lv_obj_t* GetMenuItemWidget() { return menu_item_widget_; }

    void _SetChecked(bool checked);
    void _SetGroup(MenuGroup* group) { group_ = group; }

    void _OnClickCallback();

   private:
    lv_obj_t* menu_item_widget_;
    lv_obj_t* icon_;
    lv_obj_t* title_;
    MenuItemCallback callback_;
    MenuGroup* group_;

    bool checked_ = false;
};

class MenuGroup {
   public:
    MenuGroup() = default;
    ~MenuGroup() { menu_items_.clear(); }

    void AddMenuItem(MenuItem* menu_item) {
        menu_item->_SetGroup(this);
        menu_items_.push_back(menu_item);
    }

    void _OnMenuItemClick(MenuItem* menu_item) {
        for (MenuItem* item : menu_items_) {
            if (item != menu_item) {
                item->_SetChecked(false);
            }
        }
        menu_item->_SetChecked(true);
    }

   private:
    std::vector<MenuItem*> menu_items_;
};

#endif