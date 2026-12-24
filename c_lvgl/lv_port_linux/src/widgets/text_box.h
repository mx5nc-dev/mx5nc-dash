#ifndef TEXT_BOX_H
#define TEXT_BOX_H

#include "vars.h"

typedef struct {
    lv_obj_t * value_label;
    char last_text[16];
    lv_color_t last_color;
    bool initialized;
} text_box_t;

void text_box_create(text_box_t * widget, lv_obj_t * parent,
                     const char * title, const char * unit, int x, int y);
void text_box_set_value(text_box_t * widget, const _vars * variable);

#define dash1_text_box_create text_box_create
#define dash1_text_box_set_value text_box_set_value

#endif
