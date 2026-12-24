#ifndef VSS_HGAUGE_H
#define VSS_HGAUGE_H

#include "lvgl/lvgl.h"

#define VSS_HGAUGE_TICK_COUNT 9

typedef struct {
    lv_obj_t * bar;
    int32_t last_value;
    bool initialized;
    lv_point_precise_t tick_points[VSS_HGAUGE_TICK_COUNT][2];
} vss_hgauge_t;

void vss_hgauge_create(vss_hgauge_t * widget, lv_obj_t * parent,
                       int x, int y, int width, int height);
void vss_hgauge_set_value(vss_hgauge_t * widget, int32_t value);

#endif