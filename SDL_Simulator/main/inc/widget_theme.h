#ifndef WIDGET_THEME_H_
#define WIDGET_THEME_H_

#include <lvgl.h>

#define COLOR_BLUE lv_color_hex(0x2b86c3)          // 用药等提醒类
#define COLOR_HEADER_GREEN lv_color_hex(0x84d4a9)  // 作息类
#define COLOR_BEGONIA lv_color_hex(0xff8c7c)       // 纪念日，海棠红
#define COLOR_BTN_RED lv_palette_main(LV_PALETTE_RED)  // 红色



// LV_FONT_DECLARE(font_shuhei_12);
// LV_FONT_DECLARE(font_shuhei_36);
// LV_FONT_DECLARE(font_shuhei_8);

LV_FONT_DECLARE(BS_CONFIG_FONT_BIG);
LV_FONT_DECLARE(BS_CONFIG_FONT_MIDDLE);
LV_FONT_DECLARE(BS_CONFIG_FONT_SMALL);

#define FontBig BS_CONFIG_FONT_BIG 
#define FontMiddle BS_CONFIG_FONT_MIDDLE 
#define FontSmall BS_CONFIG_FONT_SMALL 

#endif