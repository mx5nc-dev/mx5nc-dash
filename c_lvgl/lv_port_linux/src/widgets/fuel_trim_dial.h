#ifndef FUEL_TRIM_DIAL_H
#define FUEL_TRIM_DIAL_H

#include "vars.h"

typedef struct {
    lv_obj_t * needle;
    lv_obj_t * value_label;
    lv_obj_t * ltft_label;
    lv_obj_t * stft_label;
    lv_point_precise_t needle_points[2];
    double last_value;
    char last_text[24];
    char last_ltft_text[40];
    char last_stft_text[40];
    lv_color_t last_color;
    bool initialized;
} fuel_trim_dial_t;

void fuel_trim_dial_get_size(int * width, int * height);
void fuel_trim_dial_create(fuel_trim_dial_t * widget, lv_obj_t * parent, int x, int y);
void fuel_trim_dial_set_value(fuel_trim_dial_t * widget, const _vars * variable, const _vars * ltft, const _vars * stft);

#endif
