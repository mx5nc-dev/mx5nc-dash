#ifndef VSS_GAUGE_H
#define VSS_GAUGE_H

#include "lvgl/lvgl.h"

typedef struct {
    lv_obj_t * scale;
    lv_obj_t * needle;
    lv_obj_t * arc;
    lv_obj_t * value_label;
    int32_t last_value;
    char last_text[16];
    bool initialized;
} vss_gauge_t;

void vss_gauge_create(vss_gauge_t * widget, lv_obj_t * parent, int x, int y);
void vss_gauge_set_value(vss_gauge_t * widget, int32_t value, const char * text);

#endif
