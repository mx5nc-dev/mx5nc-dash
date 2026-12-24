#ifndef HGAUGE_H
#define HGAUGE_H

#include "lvgl/lvgl.h"
#include "vars.h"

#define HGAUGE_HEIGHT 80

typedef struct {
    lv_obj_t * bar;
    lv_obj_t * value_label;
    double min;
    double center;
    double max;
    bool centered;
    int32_t last_value;
    int32_t last_start_value;
    lv_color_t last_color;
    bool value_initialized;
} hgauge_t;

void hgauge_create(hgauge_t * widget, lv_obj_t * parent, int x, int y, int width, const _vars * variable);
void hgauge_set_value(hgauge_t * widget, const _vars * variable);

#endif