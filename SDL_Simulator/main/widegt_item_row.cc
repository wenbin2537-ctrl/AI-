#include "widget_item_row.h"
#include "widget_theme.h"

void click_event_cb(lv_event_t* e);

WidgetItemRow::WidgetItemRow(lv_obj_t* parent,
                             ItemType type,
                             int width,
                             int height) {
    parent_ = parent;
    type_ = type;
    widget_ = nullptr;
    left_label_ = nullptr;
    right_obj_ = nullptr;
    radio_group_ = nullptr;
    radio_state_ = false;
    switch_state_ = false;

    widget_ = lv_obj_create(parent_);
    lv_obj_set_style_margin_all(widget_, 0, 0);
    lv_obj_set_layout(widget_, LV_LAYOUT_FLEX);
    lv_obj_set_flex_flow(widget_, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(widget_, LV_FLEX_ALIGN_SPACE_BETWEEN,
                          LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_bg_color(widget_, lv_color_white(), 0);
    lv_obj_set_style_pad_all(widget_, 0, 0);
    lv_obj_set_style_pad_left(widget_, 10, 0);
    lv_obj_set_style_pad_right(widget_, 10, 0);
    lv_obj_set_style_radius(widget_, 5, 0);
    lv_obj_set_size(widget_, width, height);

    left_label_ = lv_label_create(widget_);
    lv_obj_set_style_text_font(left_label_, &FontSmall, 0);
    if (type_ == ItemType::kNormalText) {
        lv_obj_set_style_text_color(left_label_, lv_color_hex(0x808080), 0);
    } else {
        lv_obj_set_style_text_color(left_label_, lv_color_hex(0x000000), 0);
    }

    switch (type_) {
        case ItemType::kNormalText:
            right_obj_ = lv_image_create(widget_);
            lv_image_set_src(right_obj_, "F:/icon_down.bin");
            break;
        case ItemType::kTitleText:
            right_obj_ = lv_label_create(widget_);
            lv_obj_set_style_text_color(right_obj_, lv_color_hex(0x000000), 0);
            lv_obj_set_style_text_font(right_obj_, &FontSmall, 0);
            break;
        case ItemType::kSwitch:
            right_obj_ = lv_switch_create(widget_);
            lv_obj_set_size(right_obj_, 30, height/3*2);
            lv_obj_add_state(right_obj_, switch_state_);
            lv_obj_add_event_cb(
                right_obj_,
                [](lv_event_t* e) {
                    lv_obj_t* obj = (lv_obj_t*)lv_event_get_target(e);
                    bool state = lv_obj_has_state(obj, LV_STATE_CHECKED);
                    WidgetItemRow* item_row =
                        (WidgetItemRow*)lv_event_get_user_data(e);
                    item_row->SetSwitchState(state);
                },
                LV_EVENT_VALUE_CHANGED, this);
            break;
        case ItemType::kRadio:
            right_obj_ = nullptr;
            lv_obj_add_flag(widget_, LV_OBJ_FLAG_CLICKABLE);
            lv_obj_add_event_cb(
                widget_,
                [](lv_event_t* e) {
                    lv_event_code_t code = lv_event_get_code(e);
                    if (code == LV_EVENT_CLICKED) {
                        WidgetItemRow* item_row =
                            (WidgetItemRow*)lv_event_get_user_data(e);
                        item_row->_OnRadioStateChanged();
                    }
                },
                LV_EVENT_CLICKED, this);
            break;
        case ItemType::kButton:
            right_obj_ = lv_image_create(widget_);
            lv_image_set_src(right_obj_, "F:/icon_right.bin");

            lv_obj_add_flag(widget_, LV_OBJ_FLAG_CLICKABLE);
            lv_obj_set_style_bg_color(widget_, lv_color_hex(0x69AAF5),
                                      LV_STATE_PRESSED);
            lv_obj_add_event_cb(
                widget_,
                [](lv_event_t* e) {
                    lv_event_code_t code = lv_event_get_code(e);
                    if (code == LV_EVENT_CLICKED) {
                        WidgetItemRow* item_row =
                            (WidgetItemRow*)lv_event_get_user_data(e);
                        if (item_row->button_callback_) {
                            item_row->button_callback_();
                        }
                    }
                },
                LV_EVENT_CLICKED, this);
            break;
        default:
            break;
    }
}

WidgetItemRow::~WidgetItemRow() {
    // 移除直接删除，避免父容器删除后再次删除导致的无效对象
}

lv_obj_t* WidgetItemRow::GetWidget() {
    return widget_;
}

void WidgetItemRow::SetTitleText(const std::string& title) {
    if (left_label_) {
        lv_label_set_text(left_label_, title.c_str());
    }
}

void WidgetItemRow::SetContentText(const std::string& content) {
    if (right_obj_ && (ItemType::kTitleText == type_)) {
        lv_label_set_text(right_obj_, content.c_str());
    }
}

void WidgetItemRow::SetTitleColor(lv_color_t color) {
    if (left_label_) {
        lv_obj_set_style_text_color(left_label_, color, 0);
    }
}

void WidgetItemRow::SetContentColor(lv_color_t color) {
    if (right_obj_ && (ItemType::kTitleText == type_)) {
        lv_obj_set_style_text_color(right_obj_, color, 0);
    }
}

void WidgetItemRow::_SetRadioState(bool state) {
    if (state && right_obj_ == nullptr) {
        right_obj_ = lv_image_create(widget_);
        lv_image_set_src(right_obj_, "F:/icon_radio.bin");
    } else {
        if (right_obj_ != nullptr) {
            lv_obj_del(right_obj_);
        }
        right_obj_ = nullptr;
    }
    radio_state_ = state;
}

void WidgetItemRow::_OnRadioStateChanged() {
    if (radio_state_) {
        return;
    }
    if (radio_group_) {
        radio_group_->SetSelectedRadio(this);
    }
}

bool WidgetItemRow::GetRadioState() {
    return radio_state_;
}

void WidgetItemRow::_SetRadioGroup(WidgetItemRowRadioGroup* radio_group) {
    radio_group_ = radio_group;
}

void WidgetItemRow::SetSwitchState(bool state) {
    if (type_ != ItemType::kSwitch) {
        return;
    }
    if (state) {
        lv_obj_add_state(right_obj_, LV_STATE_CHECKED);
    } else {
        lv_obj_clear_state(right_obj_, LV_STATE_CHECKED);
    }
    switch_state_ = state;
    if (switch_callback_) {
        switch_callback_(state);
    }
}

bool WidgetItemRow::GetSwitchState() {
    return switch_state_;
}

void WidgetItemRow::SetSwitchCallback(SwitchCallback callback) {
    switch_callback_ = std::move(callback);
}

void WidgetItemRow::SetButtonCallback(ButtonCallback callback) {
    button_callback_ = std::move(callback);
}

MenuItem::MenuItem(lv_obj_t* parent,
                   const char* icon,
                   const std::string& title,
                   bool isButton,
                   MenuItemCallback callback) {
    callback_ = std::move(callback);
    menu_item_widget_ = lv_obj_create(parent);
    lv_obj_set_size(menu_item_widget_, lv_obj_get_width(parent), 40);
    lv_obj_set_style_radius(menu_item_widget_, 0, 0);

    lv_obj_set_style_border_width(menu_item_widget_, 1, 0);
    lv_obj_set_style_border_color(menu_item_widget_, lv_color_hex(0xF0F0F0), 0);
    lv_obj_set_style_border_side(menu_item_widget_, LV_BORDER_SIDE_BOTTOM, 0);

    lv_obj_set_style_bg_color(menu_item_widget_, lv_color_white(),
                              LV_PART_MAIN);
    lv_obj_set_style_bg_color(menu_item_widget_, lv_color_hex(0x69AAF5),
                              LV_STATE_CHECKED);
    lv_obj_set_style_pad_left(menu_item_widget_, 10, 0);
    lv_obj_set_style_pad_right(menu_item_widget_, 10, 0);

    lv_obj_remove_flag(menu_item_widget_, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_layout(menu_item_widget_, LV_LAYOUT_FLEX);
    lv_obj_set_flex_flow(menu_item_widget_, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(menu_item_widget_, LV_FLEX_ALIGN_SPACE_BETWEEN,
                          LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

    icon_ = lv_img_create(menu_item_widget_);
    lv_img_set_src(icon_, icon);

    title_ = lv_label_create(menu_item_widget_);
    lv_obj_set_style_text_font(title_, &FontMiddle, LV_PART_MAIN);
    lv_label_set_text(title_, title.c_str());
    lv_obj_set_style_text_color(title_, lv_color_hex(0x808080), LV_PART_MAIN);
    lv_obj_set_style_text_color(title_, lv_color_white(), LV_STATE_CHECKED);

    lv_obj_t* right;
    if (isButton) {
        right = lv_obj_create(menu_item_widget_);
        lv_obj_remove_style_all(right);
        lv_obj_set_size(right, 16, 16);
    } else {
        right = lv_image_create(menu_item_widget_);
        lv_image_set_src(right, "F:/icon_right.bin");
    }

    lv_obj_add_event_cb(menu_item_widget_, click_event_cb, LV_EVENT_CLICKED,
                        this);
}

void MenuItem::_SetChecked(bool checked) {
    if (checked) {
        lv_obj_add_state(menu_item_widget_, LV_STATE_CHECKED);
        lv_obj_add_state(title_, LV_STATE_CHECKED);
    } else {
        lv_obj_clear_state(menu_item_widget_, LV_STATE_CHECKED);
        lv_obj_clear_state(title_, LV_STATE_CHECKED);
    }
    checked_ = checked;
}

void click_event_cb(lv_event_t* e) {
    MenuItem* item = (MenuItem*)lv_event_get_user_data(e);
    if (item) {
        item->_OnClickCallback();
    }
}

void MenuItem::_OnClickCallback() {
    if (checked_) {
        return;
    }
    if (group_) {
        group_->_OnMenuItemClick(this);
    }
    if (callback_) {
        callback_();
    }
}

WidgetItemRow* WidgetItemRowRadioGroup::GetCurrentSelectedRadio() {
    for (auto radio : radio_items_) {
        if (radio->GetRadioState()) {
            return radio;
        }
    }
    return nullptr;
}

void WidgetItemRowRadioGroup::AddRadio(WidgetItemRow* item_row) {
    radio_items_.insert(item_row);
    item_row->_SetRadioGroup(this);
}

void WidgetItemRowRadioGroup::SetSelectedRadio(WidgetItemRow* radio) {
    for (auto radioItem : radio_items_) {
        radioItem->_SetRadioState(radioItem == radio);
    }
    if (radio_group_callback_) {
        radio_group_callback_(radio);
    }
}
