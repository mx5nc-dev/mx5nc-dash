#ifndef ARTIFICIAL_HORIZON_H
#define ARTIFICIAL_HORIZON_H

#include "lvgl/lvgl.h"

#define ARTIFICIAL_HORIZON_SKY_HEX 0x3f9ada
#define ARTIFICIAL_HORIZON_GROUND_HEX 0x323232
#define ARTIFICIAL_HORIZON_INVALID_HEX 0x141414

typedef struct {
    lv_obj_t * container;
    lv_obj_t * display;
    lv_obj_t * values_label;
    lv_obj_t * missing_label;
    double roll;
    double pitch;
    bool valid;
    char last_text[80];
} artificial_horizon_t;

void artificial_horizon_create(artificial_horizon_t * widget, lv_obj_t * parent, int x, int y, int width, int height);
void artificial_horizon_set_values(artificial_horizon_t * widget, double roll, double pitch, bool valid);

#endif