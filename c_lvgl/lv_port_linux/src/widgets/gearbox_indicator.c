#include "gearbox_indicator.h"
#include <string.h>

LV_FONT_DECLARE(consolas_50)

static lv_style_t container_style;
static lv_style_t value_style;
static bool styles_initialized;

static void init_styles(void)
{
    if(styles_initialized) return;

    lv_style_init(&container_style);
    lv_style_set_radius(&container_style, 0);
    lv_style_set_bg_color(&container_style, lv_color_black());
    lv_style_set_bg_opa(&container_style, LV_OPA_TRANSP);
    lv_style_set_pad_ver(&container_style, 0);
    lv_style_set_pad_left(&container_style, 0);
    lv_style_set_border_width(&container_style, 0);
    lv_style_set_outline_color(&container_style, lv_color_make(255, 0, 0));
    lv_style_set_outline_pad(&container_style, 0);
    lv_style_set_outline_width(&container_style, 5);

    lv_style_init(&value_style);
    lv_style_set_text_color(&value_style, lv_color_white());

    styles_initialized = true;
}

void gearbox_indicator_create(gearbox_indicator_t * widget, lv_obj_t * parent, int x, int y)
{
    init_styles();

    lv_obj_t * container = lv_obj_create(parent);
    lv_obj_set_size(container, 70, 60);
    lv_obj_set_pos(container, x, y);
    lv_obj_add_style(container, &container_style, LV_PART_MAIN);
    lv_obj_remove_flag(container, LV_OBJ_FLAG_SCROLLABLE);

    widget->value_label = lv_label_create(container);
    lv_label_set_text_static(widget->value_label, "-");
    lv_obj_set_style_text_font(widget->value_label, &consolas_50, LV_PART_MAIN);
    lv_obj_set_style_text_align(widget->value_label, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
    lv_obj_center(widget->value_label);
    lv_obj_set_x(widget->value_label, 10);
    lv_obj_add_style(widget->value_label, &value_style, LV_PART_MAIN);
}

void gearbox_indicator_set_value(gearbox_indicator_t * widget, const char * value)
{
    if(!widget->initialized || strcmp(widget->last_value, value) != 0) {
        lv_label_set_text(widget->value_label, value);
        strncpy(widget->last_value, value, sizeof(widget->last_value));
        widget->last_value[sizeof(widget->last_value) - 1] = '\0';
        widget->initialized = true;
    }
}
