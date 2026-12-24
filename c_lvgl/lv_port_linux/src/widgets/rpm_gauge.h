#ifndef RPM_GAUGE_H
#define RPM_GAUGE_H

#include "lvgl/lvgl.h"

typedef struct {
    lv_obj_t * scale;
    lv_obj_t * needle;
    lv_obj_t * arc;
    lv_obj_t * value_label;
    int32_t needle_length;
    int32_t last_value;
    char last_text[16];
    bool initialized;
} rpm_gauge_t;

void rpm_gauge_create(rpm_gauge_t * widget, lv_obj_t * parent, int x, int y, int32_t size);
void rpm_gauge_set_value(rpm_gauge_t * widget, int32_t value, const char * text);

#endif
