#ifndef GEARBOX_INDICATOR_H
#define GEARBOX_INDICATOR_H

#include "lvgl/lvgl.h"

typedef struct {
    lv_obj_t * value_label;
    char last_value[16];
    bool initialized;
} gearbox_indicator_t;

void gearbox_indicator_create(gearbox_indicator_t * widget, lv_obj_t * parent, int x, int y);
void gearbox_indicator_set_value(gearbox_indicator_t * widget, const char * value);

#endif
