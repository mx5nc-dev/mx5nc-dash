#ifndef LED_INDICATOR_H
#define LED_INDICATOR_H

#include "vars.h"

typedef struct {
    lv_obj_t * led;
    var_type_t type;
    bool last_enabled;
    bool last_has_data;
    bool initialized;
} led_indicator_t;

void led_indicator_create(led_indicator_t * widget, lv_obj_t * parent,
                          const char * title, var_type_t type, int x, int y);
void led_indicator_set_value(led_indicator_t * widget, const _vars * variable);
void led_indicator_get_size(int * width, int * height);

#endif