#ifndef __WIDGET_BASE_H__
#define __WIDGET_BASE_H__

#include <lvgl.h>
#include <string>
#include "widget_theme.h"

class WidgetBase {
   public:
    WidgetBase(lv_obj_t* parent) : parent(parent) {}
    virtual ~WidgetBase();

    lv_obj_t* GetParent() { return parent; }
    lv_obj_t* GetWidget() { return widget; }
    virtual void SetVal(int type, void* params) = 0;

   protected:
    lv_obj_t* parent;
    lv_obj_t* widget;
};

#endif