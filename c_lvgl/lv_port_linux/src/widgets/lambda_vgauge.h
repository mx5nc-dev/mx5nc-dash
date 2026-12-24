#ifndef LAMBDA_VGAUGE_H
#define LAMBDA_VGAUGE_H

#include "lvgl/lvgl.h"

#define LAMBDA_VGAUGE_DEFAULT_SIZE 200

typedef struct {
    lv_obj_t * marker;
    lv_obj_t * value_label;
    lv_point_precise_t marker_points[2];
    int32_t bar_height;
    int32_t last_marker_y;
    char last_text[16];
    lv_color_t last_color;
    bool initialized;
} lambda_vgauge_t;

void lambda_vgauge_create(lambda_vgauge_t * widget, lv_obj_t * parent, int x, int y, int32_t size);
void lambda_vgauge_set_value(lambda_vgauge_t * widget, double value, const char * text);

#endif