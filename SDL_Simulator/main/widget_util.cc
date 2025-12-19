#include "widget_util.h"
#include <lvgl.h>
#include <memory>
#include <ranges>
#include <sstream>
#include <vector>
#include "bs_config.h"

#if defined(ESP_PLATFORM)
#include "bis_app.h"
#endif

void WidgetUtil::MeasureLabelText(lv_obj_t* label,
                                  lv_coord_t* out_w,
                                  lv_coord_t* out_h) {
    lv_obj_update_layout(lv_obj_get_parent(label));

    const char* text = lv_label_get_text(label);
    const lv_font_t* font = lv_obj_get_style_text_font(label, 0);

    lv_coord_t letter_space = lv_obj_get_style_text_letter_space(label, 0);
    lv_coord_t line_space = lv_obj_get_style_text_line_space(label, 0);

    lv_coord_t pad_l = lv_obj_get_style_pad_left(label, 0);
    lv_coord_t pad_r = lv_obj_get_style_pad_right(label, 0);

    lv_coord_t set_w = lv_obj_get_width(label);
    lv_coord_t max_w = LV_COORD_MAX;
    if (set_w > 0 && set_w != LV_SIZE_CONTENT) {
        max_w = set_w - pad_l - pad_r;
        if (max_w <= 0)
            max_w = 1;
    }

    lv_text_flag_t flags = LV_TEXT_FLAG_NONE;

    lv_point_t sz;
    lv_text_get_size(&sz, text, font, letter_space, line_space, max_w, flags);

    *out_w = sz.x;
    *out_h = sz.y;
}

lv_color_t WidgetUtil::ComputeGraphicInverseColor(const lv_img_dsc_t* desc,
                                                  int x,
                                                  int y,
                                                  int width,
                                                  int height) {
    if (!desc || !desc->data || width <= 0 || height <= 0)
        return lv_color_white();
    int img_w = (int)desc->header.w;
    int img_h = (int)desc->header.h;
    int x0 = x < 0 ? 0 : (x >= img_w ? img_w - 1 : x);
    int y0 = y < 0 ? 0 : (y >= img_h ? img_h - 1 : y);
    int x1 = x + width - 1;
    int y1 = y + height - 1;
    if (x1 < 0 || y1 < 0)
        return lv_color_white();
    if (x1 >= img_w)
        x1 = img_w - 1;
    if (y1 >= img_h)
        y1 = img_h - 1;
    if (x0 > x1 || y0 > y1)
        return lv_color_white();

    uint64_t sum_r = 0, sum_g = 0, sum_b = 0;
    uint64_t count = 0;
    for (int py = y0; py <= y1; ++py) {
        for (int px = x0; px <= x1; ++px) {
            uint16_t c565;
            if (!sample_rgb565_at(desc, px, py, &c565))
                continue;
            uint8_t r, g, b;
            rgb565_to_rgb888(c565, r, g, b);
            sum_r += r;
            sum_g += g;
            sum_b += b;
            ++count;
        }
    }
    if (count == 0)
        return lv_color_white();
    uint8_t r_avg = (uint8_t)(sum_r / count);
    uint8_t g_avg = (uint8_t)(sum_g / count);
    uint8_t b_avg = (uint8_t)(sum_b / count);

    uint16_t lum =
        (uint16_t)((299u * r_avg + 587u * g_avg + 114u * b_avg) / 1000u);
    return lum >= 128 ? lv_color_black() : lv_color_white();
}

void WidgetUtil::rgb565_to_rgb888(uint16_t c565,
                                  uint8_t& r8,
                                  uint8_t& g8,
                                  uint8_t& b8) {
    uint8_t r5 = (c565 >> 11) & 0x1F;
    uint8_t g6 = (c565 >> 5) & 0x3F;
    uint8_t b5 = c565 & 0x1F;
    r8 = (r5 * 255 + 15) / 31;
    g8 = (g6 * 255 + 31) / 63;
    b8 = (b5 * 255 + 15) / 31;
}

bool WidgetUtil::sample_rgb565_at(const lv_img_dsc_t* desc,
                                  int px,
                                  int py,
                                  uint16_t* out565) {
    if (!desc || !out565 || !desc->data)
        return false;
    uint32_t w = desc->header.w;
    uint32_t h = desc->header.h;
    if (px < 0 || py < 0 || px >= (int)w || py >= (int)h)
        return false;
    const uint8_t* base = (const uint8_t*)desc->data;
    uint32_t pixels = w * h;
    uint32_t bpp = pixels ? (desc->data_size / pixels) : 0;  // 2 or 3
    if (bpp != 2 && bpp != 3)
        return false;
    uint64_t offset = ((uint64_t)py * w + (uint64_t)px) * bpp;
    if (offset + bpp > desc->data_size)
        return false;
    const uint8_t* p = base + offset;
    *out565 = (uint16_t)p[0] | ((uint16_t)p[1] << 8);
    return true;
}

std::string WidgetUtil::wrapText(const std::string& text, int maxWidth) {
    // 自动按 UTF-8 字符（而非字节）计数，每 28 个字符换行；保留原有换行符
    std::ostringstream os;
    int char_count = 0;
    for (size_t i = 0; i < text.size(); ++i) {
        unsigned char byte = static_cast<unsigned char>(text[i]);
        if (byte == '\n') {
            // 原文本已有换行，直接重置字符计数
            char_count = 0;
            os << '\n';
            continue;
        }
        // UTF-8 中续字节以 10xxxxxx 开头；只有首字节才表示一个新字符
        if ((byte & 0xC0) != 0x80) {
            if (char_count >= maxWidth) {
                os << '\n';
                char_count = 0;
            }
            ++char_count;
        }
        os << byte;
    }
    return os.str();
}

WidgetHeader::WidgetHeader(lv_obj_t* parent, bool show_datetime)
    : WidgetBase(parent) {
    widget = lv_obj_create(parent);
    lv_obj_remove_style_all(widget);
    lv_obj_set_style_pad_left(widget, 10, 0);
    lv_obj_set_style_pad_right(widget, 10, 0);
    lv_obj_set_layout(widget, LV_LAYOUT_FLEX);
    lv_obj_set_flex_flow(widget, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(widget, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER,
                          LV_FLEX_ALIGN_CENTER);

    // 320/32=10
    lv_obj_set_size(widget, LV_HOR_RES, LV_PCT(10));
    lv_obj_set_style_bg_color(widget, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(widget, LV_OPA_20, 0);
    lv_obj_set_style_text_font(widget, &FontMiddle, 0);
    lv_obj_set_style_text_align(widget, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_color(widget, lv_color_white(), 0);

    if (show_datetime) {
        datetime_label = lv_label_create(widget);
        lv_label_set_text(datetime_label, "-");
        lv_obj_align(datetime_label, LV_ALIGN_LEFT_MID, 0, 0);
        lv_obj_set_style_margin_right(datetime_label, 5, 0);
    }
    lv_obj_t* tmp = lv_obj_create(widget);
    lv_obj_remove_style_all(tmp);
    // 使用 flex 布局管理内部图标与滚动文字，滚动文字占满剩余宽度
    lv_obj_set_layout(tmp, LV_LAYOUT_FLEX);
    lv_obj_set_flex_flow(tmp, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(tmp, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER,
                          LV_FLEX_ALIGN_CENTER);
    lv_obj_set_flex_grow(tmp, 1);

    lv_obj_t* icon = lv_img_create(tmp);
    lv_img_set_src(icon, "F:/icon_notice.bin");
    lv_obj_set_style_margin_right(icon, 5, 0);

    scroll_label = lv_label_create(tmp);
    lv_label_set_long_mode(scroll_label, LV_LABEL_LONG_SCROLL_CIRCULAR);
    lv_label_set_text(scroll_label, "");
    // 让标签扩展占满剩余空间，宽度受父容器限制，从而触发长文本滚动
    lv_obj_set_flex_grow(scroll_label, 1);
    lv_obj_set_width(scroll_label, LV_PCT(100));
    lv_obj_set_style_text_align(scroll_label, LV_TEXT_ALIGN_LEFT, 0);

    battery_label = lv_label_create(widget);
    lv_label_set_text(battery_label, "100%");
    lv_obj_set_style_margin_right(battery_label, 6, 0);
    lv_obj_set_style_margin_left(battery_label, 6, 0);

    createBatteryBar();
    lv_bar_set_value(battery_bar_, 50, LV_ANIM_ON);
}

WidgetHeader::~WidgetHeader() {
    LV_LOG_INFO("-----WidgetHeader::~WidgetHeader");
}

void WidgetHeader::SetScrollText(const std::string& scroll_text) {
    scroll_text_ = std::move(scroll_text);
    lv_label_set_text(scroll_label, scroll_text_.c_str());
}

void WidgetHeader::SetDatetime(const std::string& datetime) {
    if (datetime_label == nullptr) {
        return;
    }
    lv_label_set_text(datetime_label, datetime.c_str());
}

void WidgetHeader::SetBattery(int percent) {
    std::ostringstream oss;
    oss << percent << "%";
    lv_label_set_text(battery_label, oss.str().c_str());
    if (percent < 20) {
        lv_obj_set_style_text_color(battery_label, lv_color_hex(0xFF0000), 0);
    } else {
        lv_obj_set_style_text_color(battery_label, lv_color_white(), 0);
    }
    if (battery_bar_) {
        lv_bar_set_value(battery_bar_, percent, LV_ANIM_ON);
    }
}

void WidgetHeader::SetChangeStatus(bool is_changing) {
    if (is_changing) {
        if (battery_bar_) {
            lv_obj_delete(battery_bar_);
            lv_obj_delete(battery_bar_point_);
            battery_bar_ = nullptr;
            battery_bar_point_ = nullptr;
        }
        if (battery_change_icon == nullptr) {
            battery_change_icon = lv_img_create(widget);
            lv_img_set_src(battery_change_icon, "F:/icon_change.bin");
        }

    } else {
        if (battery_change_icon) {
            lv_obj_del(battery_change_icon);
            battery_change_icon = nullptr;
        }
        if (battery_bar_ == nullptr) {
            createBatteryBar();
        }
    }
}

void WidgetHeader::createBatteryBar() {
    if (battery_bar_) {
        lv_obj_del(battery_bar_);
    }
    if (battery_bar_point_) {
        lv_obj_del(battery_bar_point_);
    }
    battery_bar_ = lv_bar_create(widget);
    lv_obj_set_size(battery_bar_, 20, 12);
    lv_bar_set_range(battery_bar_, 0, 100);
    lv_obj_set_style_radius(battery_bar_, 2, 0);
    lv_obj_set_style_radius(battery_bar_, 2, LV_PART_INDICATOR);
    lv_obj_set_style_bg_color(battery_bar_, lv_color_hex(0xFCFEFA),
                              LV_PART_INDICATOR);
    lv_obj_set_style_bg_color(battery_bar_, lv_color_hex(0x98999D), 0);
    lv_obj_set_style_bg_opa(battery_bar_, LV_OPA_50, 0);

    battery_bar_point_ = lv_obj_create(widget);
    lv_obj_set_size(battery_bar_point_, 2, 6);
    lv_obj_set_style_bg_color(battery_bar_point_, lv_color_hex(0x00FF00), 0);
    lv_obj_align_to(battery_bar_point_, battery_bar_, LV_ALIGN_OUT_RIGHT_MID, 1,
                    0);
}

void WidgetHeader::SetVal(int type, void* params) {}

// ===================== 描边文字控件 =====================

StrokeLabel::StrokeLabel(lv_obj_t* parent,
                         const std::string& text,
                         const lv_font_t* font,
                         lv_color_t color,
                         lv_color_t stroke_color,
                         int stroke_width) {
    canvas_ = lv_canvas_create(parent);
    // 初始占位 1x1；实际尺寸在 UpdateWordDay 中按文本测量后设置
    canvas_buf_.resize(1 * 4);
    lv_canvas_set_buffer(canvas_, canvas_buf_.data(), 1, 1,
                         LV_COLOR_FORMAT_ARGB8888);
    font_ = font;
    color_ = color;
    stroke_color_ = stroke_color;
    stroke_width_ = stroke_width;
    if (text.empty()) {
        return;
    }
    SetText(text);
}

StrokeLabel::StrokeLabel(lv_obj_t* parent,
                         const lv_font_t* font,
                         lv_color_t color,
                         lv_color_t stroke_color,
                         int stroke_width)
    : StrokeLabel(parent, "", font, color, stroke_color, stroke_width) {}

StrokeLabel::StrokeLabel(lv_obj_t* parent, const lv_font_t* font)
    : StrokeLabel(parent, "", font, lv_color_white(), lv_color_black(), 1) {}

StrokeLabel::StrokeLabel(lv_obj_t* parent) : StrokeLabel(parent, nullptr) {}

StrokeLabel::~StrokeLabel() {
    canvas_buf_.clear();
}

void StrokeLabel::SetFont(const lv_font_t* font) {
    font_ = font;
}

void StrokeLabel::SetColor(lv_color_t color) {
    color_ = std::move(color);
}

void StrokeLabel::SetStrokeColor(lv_color_t stroke_color) {
    stroke_color_ = std::move(stroke_color);
}

void StrokeLabel::SetStrokeWidth(int stroke_width) {
    stroke_width_ = stroke_width;
}

void StrokeLabel::DeleteLabel() {
    if (canvas_) {
        lv_obj_del(canvas_);
        canvas_ = nullptr;
    }
}

lv_obj_t* StrokeLabel::GetLabel() {
    return canvas_;
}

void StrokeLabel::SetText(const std::string& text) {
    lv_point_t sz;
    lv_text_get_size(&sz, text.c_str(), font_,
                     /*letter_space*/ 0, /*line_space*/ 0,
                     /*max_w*/ LV_COORD_MAX, /*flags*/ LV_TEXT_FLAG_NONE);

    // 描边厚度（像素）
    const int stroke_px = stroke_width_;
    const int pad = stroke_px;  // 给描边留出一圈内边距
    const int w = sz.x + pad * 2;
    const int h = sz.y + pad * 2;

    // 准备 Canvas 缓冲并设置尺寸（含透明背景）
    canvas_buf_.assign(static_cast<size_t>(w * h * 4), 0);
    lv_canvas_set_buffer(canvas_, canvas_buf_.data(), w, h,
                         LV_COLOR_FORMAT_ARGB8888);
    lv_canvas_fill_bg(canvas_, stroke_color_, LV_OPA_TRANSP);

    // 绘制描边 + 正文（v9 使用 canvas layer + lv_draw_label）
    lv_layer_t layer;
    lv_canvas_init_layer(canvas_, &layer);

    lv_draw_label_dsc_t dsc;
    lv_draw_label_dsc_init(&dsc);
    dsc.font = font_;
    dsc.opa = LV_OPA_100;
    dsc.text = text.c_str();
    dsc.text_local = false;

    const lv_color_t stroke_color = stroke_color_;
    const lv_color_t fill_color = color_;

    const lv_point_t dirs[8] = {
        {-stroke_px, -stroke_px}, {0, -stroke_px},
        {stroke_px, -stroke_px},  {-stroke_px, 0},
        {stroke_px, 0},           {-stroke_px, stroke_px},
        {0, stroke_px},           {stroke_px, stroke_px}};

    // 统一的绘制区域（限制文本最大绘制宽度与高度）
    lv_area_t draw_area;
    draw_area.x1 = pad;
    draw_area.y1 = pad;
    draw_area.x2 = pad + (w - pad * 2) - 1;
    draw_area.y2 = pad + (h - pad * 2) - 1;

    // 先画描边：八方向各一次
    for (int i = 0; i < 8; ++i) {
        lv_area_t area = draw_area;
        lv_area_move(&area, dirs[i].x, dirs[i].y);
        dsc.color = stroke_color;
        lv_draw_label(&layer, &dsc, &area);
    }

    // 再画主文本：居中位置
    dsc.color = fill_color;
    lv_draw_label(&layer, &dsc, &draw_area);

    lv_canvas_finish_layer(canvas_, &layer);
}

// ===================== 页面栈管理 =====================

void ScreenStackManage::RegisterScreenFactory(const std::string& screenName,
                                              ScreenFactory factory) {
    screen_factories_[screenName] = factory;
}

void ScreenStackManage::UnregisterScreenFactory(const std::string& screenName) {
    screen_factories_.erase(screenName);
}

bool ScreenStackManage::IsScreenRegister(const std::string& screenName) {
    return screen_factories_.find(screenName) != screen_factories_.end();
}

std::shared_ptr<WidgetBase> ScreenStackManage::GetActiveScreen() {
    if (stack_.empty())
        return nullptr;
    return stack_.back().page;
}

const std::string& ScreenStackManage::GetActiveScreenName() {
    if (stack_.empty()) {
        static std::string empty_name = "";
        return empty_name;
    }
    return stack_.back().name;
}

void ScreenStackManage::StartScreen(const std::string& screenName,
                                    lv_scr_load_anim_t anim,
                                    uint32_t time,
                                    uint32_t delay,
                                    bool auto_delete_prev) {
    if (!IsScreenRegister(screenName)) {
        LV_LOG_ERROR("Screen %s not register", screenName.c_str());
        return;
    }
    if (GetActiveScreenName() == screenName) {
        LV_LOG_INFO("Screen %s already active", screenName.c_str());
        return;
    }
    // 新建页面
    auto screen = screen_factories_[screenName]();
    if (!screen) {
        LV_LOG_ERROR("Screen %s create failed", screenName.c_str());
        return;
    }
    // 删除旧页面
    if (auto_delete_prev && !stack_.empty()) {
        auto& pre = stack_.back();
        lv_group_remove_all_objs(pre.group);
        lv_group_delete(pre.group);
        pre.page.reset();
        stack_.pop_back();
    }
    // 添加到页面栈
    lv_obj_t* root = screen->GetWidget();
    if (!root) {
        LV_LOG_ERROR("Screen %s get widget failed", screenName.c_str());
        return;
    }
    // 创建新的页面组
    lv_group_t* group = lv_group_create();
    stack_.push_back({screenName, std::move(screen), root, group});
    lv_indev_set_group(lv_indev_get_next(NULL), group);
    lv_group_add_obj(group, root);
    // 加载页面
    lv_screen_load_anim(root, anim, time, delay, auto_delete_prev);
}

void ScreenStackManage::DestroyScreen(const std::string& screenName,
                                      lv_scr_load_anim_t anim,
                                      uint32_t time,
                                      uint32_t delay) {
    if (!IsScreenRegister(screenName)) {
        LV_LOG_ERROR("Screen %s not register", screenName.c_str());
        return;
    }
    int idx = -1;
    for (size_t i = 0; i < stack_.size(); i++) {
        if (stack_[i].name == screenName) {
            idx = i;
            break;
        }
    }
    if (idx == -1) {
        LV_LOG_ERROR("Screen %s not found", screenName.c_str());
        return;
    }
    // 删除页面
    lv_group_remove_all_objs(stack_[idx].group);
    lv_group_delete(stack_[idx].group);
    stack_[idx].page.reset();
    stack_.erase(stack_.begin() + idx);
    if (stack_.empty()) {
        lv_screen_load_anim(lv_obj_create(NULL), anim, time, delay, true);
        return;
    }
    // 加载上一个页面
    auto& prev = stack_.back();
    lv_screen_load_anim(prev.root, anim, time, delay, true);
}

void ScreenStackManage::DestroyScreen(std::shared_ptr<WidgetBase> screen,
                                      lv_scr_load_anim_t anim,
                                      uint32_t time,
                                      uint32_t delay) {
    if (screen == nullptr) {
        LV_LOG_ERROR("Screen  is nullptr");
        return;
    }
    for (auto& item : stack_) {
        if (item.page == screen) {
            DestroyScreen(item.name, anim, time, delay);
            return;
        }
    }
    LV_LOG_ERROR("Screen not found in stack");
}

void ScreenStackManage::LoadDesktopScreen(lv_scr_load_anim_t anim,
                                          uint32_t time,
                                          uint32_t delay,
                                          bool auto_delete_prev) {
    int desktop_style =
        BsConfig::GetInstance().GetIntValue(BS_CONFIG_KEY_DESKTOP_STYLE);
    if (desktop_style == 0) {
        StartScreen(ScreenDef::DESKTOP_1_NAME, anim, time, delay,
                    auto_delete_prev);
    } else {
        StartScreen(ScreenDef::DESKTOP_2_NAME, anim, time, delay,
                    auto_delete_prev);
    }
}

// GalleryWidget Implementation

GalleryWidget::GalleryWidget(lv_obj_t* parent,
                             PlaceholderCreator placeholder_creator)
    : WidgetBase(parent),
      gm_(nullptr),
      placeholder_creator_(placeholder_creator),
      placeholder_obj_(nullptr) {
    
    safe_wrapper_ = std::make_shared<SafeWrapper>();
    safe_wrapper_->widget = this;

    widget = lv_tileview_create(parent);

    // 隐藏滚动条
    lv_obj_set_scrollbar_mode(widget, LV_SCROLLBAR_MODE_OFF);
}

GalleryWidget::~GalleryWidget() {
    if (safe_wrapper_) {
        std::lock_guard<std::mutex> lock(safe_wrapper_->mutex);
        safe_wrapper_->widget = nullptr;
    }
    if (widget) {
        if (event_dsc_) {
            lv_obj_remove_event_dsc(widget, event_dsc_);
            event_dsc_ = nullptr;
        }
        if (scroll_event_dsc_) {
            lv_obj_remove_event_dsc(widget, scroll_event_dsc_);
            scroll_event_dsc_ = nullptr;
        }
    }
}

void GalleryWidget::AttachGalleryManager(GalleryManager* manager) {
    gm_ = manager;
}

void GalleryWidget::RebuildGallery() {
    if (left_obj) {
        lv_obj_del(left_obj);
        left_obj = nullptr;
    }
    if (right_obj) {
        lv_obj_del(right_obj);
        right_obj = nullptr;
    }
    if (center_obj) {
        lv_obj_del(center_obj);
        center_obj = nullptr;
    }

    if (event_dsc_) {
        lv_obj_remove_event_dsc(widget, event_dsc_);
        event_dsc_ = nullptr;
    }
    if (scroll_event_dsc_) {
        lv_obj_remove_event_dsc(widget, scroll_event_dsc_);
        scroll_event_dsc_ = nullptr;
    }

    if (!gm_)
        return;
    int total_count = gm_->totalCount();
    if (total_count == 0) {
        left_obj = lv_tileview_add_tile(widget, 0, 0, LV_DIR_NONE);
        placeholder_obj_ = placeholder_creator_(left_obj);
        lv_tileview_set_tile(widget, left_obj, LV_ANIM_OFF);
        return;
    }

    if (total_count == 1) {
        left_obj = lv_tileview_add_tile(widget, 0, 0, LV_DIR_NONE);
        lv_tileview_set_tile(widget, left_obj, LV_ANIM_OFF);
        lv_obj_t* img = lv_img_create(left_obj);
        lv_img_set_src(img, gm_->GetImageAtRelative(-1)->getGetImageDesc());
        return;
    }

    if (!gm_->isAannular()) {
        if (total_count > 1) {
            left_obj = lv_tileview_add_tile(widget, 0, 0, LV_DIR_RIGHT);
        }
        if (total_count > 2) {
            center_obj = lv_tileview_add_tile(
                widget, 1, 0, (lv_dir_t)(LV_DIR_RIGHT | LV_DIR_LEFT));
            right_obj = lv_tileview_add_tile(widget, 2, 0, LV_DIR_LEFT);
            lv_tileview_set_tile(widget, center_obj, LV_ANIM_OFF);
        } else {
            center_obj = lv_tileview_add_tile(widget, 1, 0, LV_DIR_LEFT);
            lv_tileview_set_tile(widget, left_obj, LV_ANIM_OFF);
        }
    } else {
        left_obj = lv_tileview_add_tile(widget, 0, 0, LV_DIR_RIGHT);
        center_obj = lv_tileview_add_tile(
            widget, 1, 0, (lv_dir_t)(LV_DIR_RIGHT | LV_DIR_LEFT));
        right_obj = lv_tileview_add_tile(widget, 2, 0, LV_DIR_LEFT);
        lv_tileview_set_tile(widget, center_obj, LV_ANIM_OFF);
    }

    auto img = lv_img_create(left_obj);
    lv_obj_set_user_data(img, gm_->GetPictureAtRelative(-1));
    lv_img_set_src(img, gm_->GetImageAtRelative(-1)->getGetImageDesc());

    if (center_obj) {
        img = lv_img_create(center_obj);
        lv_obj_set_user_data(img, gm_->GetPictureAtRelative(0));
        lv_img_set_src(img, gm_->GetImageAtRelative(0)->getGetImageDesc());
    }

    if (right_obj) {
        img = lv_img_create(right_obj);
        lv_obj_set_user_data(img, gm_->GetPictureAtRelative(1));
        lv_img_set_src(img, gm_->GetImageAtRelative(1)->getGetImageDesc());
    }

    if (total_count > 2 || gm_->isAannular()) {
        event_dsc_ = lv_obj_add_event_cb(
            widget,
            [](lv_event_t* e) {
                auto self =
                    static_cast<GalleryWidget*>(lv_event_get_user_data(e));
                if (!self) {
                    return;
                }
                self->_OnChangeHandler(e);
            },
            LV_EVENT_VALUE_CHANGED, this);
        scroll_event_dsc_ = lv_obj_add_event_cb(
            widget,
            [](lv_event_t* e) {
                auto self =
                    static_cast<GalleryWidget*>(lv_event_get_user_data(e));
                if (!self) {
                    return;
                }
                self->_OnChangeHandler(e);
            },
            LV_EVENT_SCROLL_END, this);
    }
}

void GalleryWidget::_OnChangeHandler(lv_event_t* e) {
    lv_event_code_t code = lv_event_get_code(e);
    lv_obj_t* curr_obj = lv_tileview_get_tile_active(widget);
    if (code == LV_EVENT_VALUE_CHANGED) {
        if (!is_update_view) {
            return;
        }
        if (curr_obj == left_obj) {
            _ToLeftHandler();
        } else if (curr_obj == right_obj) {
            _ToRightHandler();
        }
    } else {
        if (curr_obj == center_obj) {
            return;
        }
        trigger_scroll_count++;
        if (trigger_scroll_count >= 2 || isAuto) {
            isAuto = false;
#if defined(ESP_PLATFORM)
            std::weak_ptr<SafeWrapper> weak_wrapper = safe_wrapper_;
            BisApp::GetInstance().AddAsyncTask([weak_wrapper, this]() {
                auto wrapper = weak_wrapper.lock();
                if (!wrapper) return;
                std::lock_guard<std::mutex> lock(wrapper->mutex);
                if (!wrapper->widget) return;
#endif            
                trigger_scroll_count = 0;
                is_update_view = true;
                if (scroll_direction) {
                    gm_->IncrementCursor();
                } else {
                    gm_->DecrementCursor();
                }
#if defined(ESP_PLATFORM)
                // Passing a new'd weak_ptr to the callback to ensure lifetime safety
                auto* weak_ptr_param = new std::weak_ptr<SafeWrapper>(weak_wrapper);
                lv_async_call(
                    [](void* params) {
                        auto* weak_ptr_ptr = static_cast<std::weak_ptr<SafeWrapper>*>(params);
                        if (auto wrapper_inner = weak_ptr_ptr->lock()) {
                            std::lock_guard<std::mutex> lock_inner(wrapper_inner->mutex);
                            if (wrapper_inner->widget) {
                                wrapper_inner->widget->_UpdateTileView();
                            }
                        }
                        delete weak_ptr_ptr;
                    },
                    weak_ptr_param);
#else
            _UpdateTileView();
#endif
#if defined(ESP_PLATFORM)
            });
#endif
        }
    }
}

void GalleryWidget::_ToLeftHandler() {
    is_update_view = false;
    scroll_direction = false;
}

void GalleryWidget::_ToRightHandler() {
    is_update_view = false;
    scroll_direction = true;
}

bool GalleryWidget::_UpdateImageSrc() {
    lv_obj_t* img;

    if (left_obj) {
        img = lv_obj_get_child(left_obj, 0);
        auto pic = gm_->GetPictureAtRelative(-1);
        entity_picture_t* old_pic =
            (entity_picture_t*)lv_obj_get_user_data(img);
        if (old_pic->filepath == pic->filepath) {
            return false;
        }
        lv_obj_set_user_data(img, pic);
        lv_img_set_src(img, gm_->GetImageAtRelative(-1)->getGetImageDesc());
    }

    if (center_obj) {
        img = lv_obj_get_child(center_obj, 0);
        lv_obj_set_user_data(img, gm_->GetPictureAtRelative(0));
        lv_img_set_src(img, gm_->GetImageAtRelative(0)->getGetImageDesc());
    }

    if (right_obj) {
        img = lv_obj_get_child(right_obj, 0);
        auto pic = gm_->GetPictureAtRelative(1);
        entity_picture_t* old_pic =
            (entity_picture_t*)lv_obj_get_user_data(img);
        if (old_pic->filepath == pic->filepath) {
            return false;
        }
        lv_obj_set_user_data(img, pic);
        lv_img_set_src(img, gm_->GetImageAtRelative(1)->getGetImageDesc());
    }
    return true;
}

void GalleryWidget::_UpdateTileView() {
    // 延迟设置tile以确保图片更新完成
    if (_UpdateImageSrc()) {
        lv_tileview_set_tile(widget, center_obj, LV_ANIM_OFF);
    }
}

void GalleryWidget::NavigateToIndex(int index) {
    if (!gm_)
        return;
    int total = gm_->totalCount();
    if (total <= 0)
        return;

    gm_->SetCursor(index);
    _UpdateImageSrc();
}

void GalleryWidget::NavigateNext() {
    if (!gm_)
        return;
    int total = gm_->totalCount();
    if (total <= 1)
        return;
    isAuto = true;
    lv_tileview_set_tile(widget, right_obj, LV_ANIM_ON);
}

void GalleryWidget::NavigatePrevious() {
    if (!gm_)
        return;
    int total = gm_->totalCount();
    if (total <= 1)
        return;
    isAuto = true;
    lv_tileview_set_tile(widget, left_obj, LV_ANIM_ON);
}

/** 进度条对话框  */
ProgressDialog::ProgressDialog(lv_obj_t* parent) : WidgetBase(parent) {
    widget = lv_msgbox_create(nullptr);
    content_ = lv_msgbox_get_content(widget);
    lv_obj_set_layout(content_, LV_LAYOUT_FLEX);
    lv_obj_set_flex_flow(content_, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(content_, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER,
                          LV_FLEX_ALIGN_CENTER);
    message_label_ = lv_label_create(content_);
    lv_obj_set_style_margin_bottom(message_label_, 10, 0);
    progress_bar_ = lv_bar_create(content_);
    lv_obj_set_size(progress_bar_, LV_PCT(75), 15);
    lv_bar_set_range(progress_bar_, 0, 100);
    lv_bar_set_mode(progress_bar_, LV_BAR_MODE_NORMAL);
    lv_bar_set_start_value(progress_bar_, 0, LV_ANIM_ON);
}

ProgressDialog::~ProgressDialog() {
    lv_obj_clean(content_);
    lv_msgbox_close(widget);
    LV_LOG_INFO("ProgressDialog::~ProgressDialog");
}

void ProgressDialog::SetProgress(int progress) {
    lv_bar_set_value(progress_bar_, progress, LV_ANIM_ON);
}

void ProgressDialog::SetMessage(const std::string& message,
                                const lv_font_t* font) {
    lv_obj_set_style_text_font(message_label_, font, 0);
    lv_label_set_text(message_label_, message.c_str());
}

MessageCaption::MessageCaption(lv_obj_t* parent,
                               const std::string& message,
                               const lv_font_t* font)
    : WidgetBase(parent) {
    widget = lv_obj_create(parent ? parent : lv_scr_act());
    lv_obj_remove_style_all(widget);
    lv_obj_set_style_pad_bottom(widget, 10, 0);
    lv_obj_set_style_pad_top(widget, 10, 0);
    lv_obj_set_style_pad_left(widget, 5, 0);
    lv_obj_set_style_pad_right(widget, 5, 0);
    lv_obj_set_size(widget, LV_PCT(80), LV_SIZE_CONTENT);
    lv_obj_align_to(widget, parent, LV_ALIGN_CENTER, 0, 20);
    lv_obj_set_style_radius(widget, 8, 0);

    lv_obj_set_style_bg_color(widget, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(widget, LV_OPA_50, 0);
    lv_obj_set_style_text_align(widget, LV_TEXT_ALIGN_CENTER, 0);

    lv_obj_t* label = lv_label_create(widget);
    lv_obj_set_style_text_font(label, font, 0);
    lv_label_set_text(label, WidgetUtil::wrapText(message, 28).c_str());
    lv_obj_set_style_text_color(label, lv_color_white(), 0);
    lv_label_set_long_mode(label, LV_LABEL_LONG_SCROLL);
    lv_obj_center(label);
    is_del = false;

    lv_obj_add_event_cb(
        widget,
        [](lv_event_t* e) {
            MessageCaption* self = (MessageCaption*)lv_event_get_user_data(e);
            if (self && !self->is_del) {
                self->is_del = true;
            }
        },
        LV_EVENT_DELETE, this);
}

MessageCaption::~MessageCaption() {
    if (is_del) {
        return;
    }
    is_del = true;
    lv_obj_del(widget);
}

// 提醒对话框
ReminderDialog::ReminderDialog(lv_obj_t* parent, const msg_remind_t& remind)
    : WidgetBase(parent) {
    widget = lv_msgbox_create(nullptr);
    lv_obj_set_style_border_width(widget, 0, 0);
    lv_obj_set_style_radius(widget, 7, 0);

    content_ = lv_msgbox_get_content(widget);
    lv_obj_set_style_pad_all(content_, 10, 0);
    lv_obj_t* label = lv_label_create(content_);
    lv_obj_set_style_text_font(label, &FontMiddle, 0);
    lv_label_set_text(label, WidgetUtil::wrapText(remind.content, 12).c_str());
    lv_label_set_long_mode(label, LV_LABEL_LONG_SCROLL);
    lv_obj_set_style_text_color(label, lv_color_hex(0x303133), 0);

    label = lv_msgbox_add_title(widget, remind.title.c_str());
    lv_obj_set_style_text_font(label, &FontMiddle, 0);
    lv_obj_t* header = lv_msgbox_get_header(widget);
    lv_color_t color = COLOR_BLUE;
    if (remind.type <= 2) {
        color = COLOR_BEGONIA;
    } else if (remind.type == 1) {
        color = COLOR_HEADER_GREEN;
    }
    lv_obj_set_style_bg_color(header, color, 0);
    lv_obj_set_style_text_color(label, lv_color_white(), 0);

    lv_obj_t* btn = lv_msgbox_add_footer_button(widget, "好的");
    lv_obj_set_width(btn, LV_PCT(30));
    lv_obj_set_height(btn, LV_SIZE_CONTENT);
    lv_obj_set_style_bg_color(btn, COLOR_BTN_RED, 0);

    label = lv_obj_get_child(btn, 0);
    lv_obj_set_style_text_color(label, lv_color_white(), 0);
    lv_obj_set_style_text_font(label, &FontSmall, 0);

    lv_obj_add_event_cb(
        btn,
        [](lv_event_t* e) {
            lv_obj_t* obj = (lv_obj_t*)lv_event_get_user_data(e);
            lv_msgbox_close(obj);
        },
        LV_EVENT_CLICKED, widget);
}

void ReminderDialog::Dismiss() {
    lv_msgbox_close(widget);
}

namespace {
void VolumeControlEventCb(lv_event_t* e) {
    lv_obj_t* obj = (lv_obj_t*)lv_event_get_target(e);

    lv_draw_label_dsc_t label_dsc;
    lv_draw_label_dsc_init(&label_dsc);
    label_dsc.font = LV_FONT_DEFAULT;

    char buf[8];
    lv_snprintf(buf, sizeof(buf), "%d", (int)lv_bar_get_value(obj));

    lv_point_t txt_size;
    lv_text_get_size(&txt_size, buf, label_dsc.font, label_dsc.letter_space,
                     label_dsc.line_space, LV_COORD_MAX, label_dsc.flag);

    lv_area_t txt_area;
    txt_area.x1 = 0;
    txt_area.x2 = txt_size.x - 1;
    txt_area.y1 = 0;
    txt_area.y2 = txt_size.y - 1;

    lv_area_t indic_area;
    lv_obj_get_coords(obj, &indic_area);
    lv_area_set_width(&indic_area, lv_area_get_width(&indic_area) *
                                       lv_bar_get_value(obj) / 100);

    /*If the indicator is long enough put the text inside on the right*/
    if (lv_area_get_width(&indic_area) > txt_size.x + 20) {
        lv_area_align(&indic_area, &txt_area, LV_ALIGN_RIGHT_MID, -6, 0);
        label_dsc.color = lv_color_black();
    }
    /*If the indicator is still short put the text out of it on the right*/
    else {
        lv_area_align(&indic_area, &txt_area, LV_ALIGN_OUT_RIGHT_MID, 6, 0);
        label_dsc.color = lv_color_black();
    }
    label_dsc.text = buf;
    label_dsc.text_local = true;
    lv_layer_t* layer = lv_event_get_layer(e);
    lv_draw_label(layer, &label_dsc, &txt_area);
}
};  // namespace

VolumeControl::~VolumeControl() {
    if (progress_bar_) {
        lv_obj_del(progress_bar_);
    }
    if (volume_timer_) {
        if (lv_is_initialized()) {
            // 如果LVGL没有销毁，就删除定时器
            lv_timer_del(volume_timer_);
        }
    }
}

void VolumeControl::SetVolume(int volume) {
    if (volume < 0 || volume > 100) {
        return;
    }
    volume_ = volume;
    if (progress_bar_) {
        lv_bar_set_value(progress_bar_, volume_, LV_ANIM_ON);
        if (volume_timer_) {
            lv_timer_pause(volume_timer_);
            lv_timer_reset(volume_timer_);
            lv_timer_resume(volume_timer_);
        }
    }
}

void VolumeControl::Show() {
    if (progress_bar_) {
        if (cls == nullptr || !lv_obj_has_class(progress_bar_, cls)) {
            Hide();
        } else {
            return;
        }
    }
    progress_bar_ = lv_bar_create(lv_scr_act());
    cls = lv_obj_get_class(progress_bar_);
    lv_obj_set_size(progress_bar_, LV_PCT(41), 20);
    lv_bar_set_range(progress_bar_, 0, 100);
    lv_bar_set_mode(progress_bar_, LV_BAR_MODE_NORMAL);
    lv_bar_set_start_value(progress_bar_, 0, LV_ANIM_ON);
    lv_bar_set_value(progress_bar_, volume_, LV_ANIM_ON);
    lv_obj_align_to(progress_bar_, lv_scr_act(), LV_ALIGN_BOTTOM_MID, 0, -40);

    // 设置样式
    lv_obj_set_style_bg_color(progress_bar_, lv_color_hex(0xE5E5E5), 0);
    lv_obj_set_style_bg_opa(progress_bar_, LV_OPA_80, 0);
    lv_obj_set_style_bg_color(progress_bar_, lv_color_white(),
                              LV_PART_INDICATOR);
    lv_obj_set_style_radius(progress_bar_, 7, 0);
    lv_obj_set_style_radius(progress_bar_, 7, LV_PART_INDICATOR);

    lv_obj_add_event_cb(progress_bar_, VolumeControlEventCb,
                        LV_EVENT_DRAW_MAIN_END, NULL);

    volume_timer_ = lv_timer_create(
        [](lv_timer_t* timer) {
            VolumeControl* volume_control =
                (VolumeControl*)lv_timer_get_user_data(timer);
            volume_control->Hide();
        },
        3000, this);

    lv_obj_add_event_cb(
        progress_bar_,
        [](lv_event_t* e) {
            VolumeControl* volume_control =
                (VolumeControl*)lv_event_get_user_data(e);
            if (volume_control->cls != nullptr) {
                volume_control->progress_bar_ = nullptr;
            }
        },
        LV_EVENT_DELETE, this);
}

void VolumeControl::Hide() {
    if (progress_bar_) {
        cls = nullptr;
        lv_obj_delete(progress_bar_);
        progress_bar_ = nullptr;
    }
    if (volume_timer_) {
        lv_timer_del(volume_timer_);
        volume_timer_ = nullptr;
    }
}
