#ifndef FUEL_TRIM_GAUGE_H
#define FUEL_TRIM_GAUGE_H

#include "vars.h"

typedef struct {
    lv_obj_t * marker;
    lv_obj_t * value_label;
    lv_point_precise_t marker_points[2];
    int32_t last_marker_x;
    char last_text[24];
    lv_color_t last_color;
    bool initialized;
} fuel_trim_gauge_t;

void fuel_trim_gauge_create(fuel_trim_gauge_t * widget, lv_obj_t * parent, int x, int y);
void fuel_trim_gauge_set_value(fuel_trim_gauge_t * widget, const _vars * variable);

#endif