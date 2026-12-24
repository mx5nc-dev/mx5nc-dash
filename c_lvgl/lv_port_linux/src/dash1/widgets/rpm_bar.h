#ifndef DASH1_RPM_BAR_H
#define DASH1_RPM_BAR_H

#include "lvgl/lvgl.h"

typedef struct {
    lv_obj_t * bar;
} dash1_rpm_bar_t;

void dash1_rpm_bar_create(dash1_rpm_bar_t * widget, lv_obj_t * parent,
                          int32_t minimum, int32_t maximum);
void dash1_rpm_bar_set_value(dash1_rpm_bar_t * widget, int32_t value);

#endif
