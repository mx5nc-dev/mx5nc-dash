#ifndef LAMBDA_HGAUGE_H
#define LAMBDA_HGAUGE_H

#include "lvgl/lvgl.h"

#define LAMBDA_HGAUGE_DEFAULT_SIZE 200

typedef struct {
    lv_obj_t * marker;
    lv_obj_t * value_label;
    lv_point_precise_t marker_points[2];
    int32_t last_marker_x;
    char last_text[16];
    lv_color_t last_color;
    bool initialized;
} lambda_hgauge_channel_t;

typedef struct {
    lambda_hgauge_channel_t lambda;
    lambda_hgauge_channel_t lsu;
    int32_t bar_x;
    int32_t bar_width;
} lambda_hgauge_t;

void lambda_hgauge_create(lambda_hgauge_t * widget, lv_obj_t * parent, int x, int y, int32_t size);
void lambda_hgauge_set_values(lambda_hgauge_t * widget, double lambda_value, const char * lambda_text, double lsu_value, const char * lsu_text);

#endif
