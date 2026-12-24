#ifndef METRIC_BOX_H
#define METRIC_BOX_H

#include "vars.h"

typedef struct {
    lv_obj_t * container;
    lv_obj_t * value_label;
    char last_text[16];
    lv_color_t last_color;
    bool initialized;
} metric_box_t;

void metric_box_create(metric_box_t * widget, lv_obj_t * parent, const char * title, const char * unit, int x, int y);
void metric_box_set_value(metric_box_t * widget, const _vars * variable);
void metric_box_get_size(int * width, int * height);

#endif