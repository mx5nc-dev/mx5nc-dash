#include "metric_box.h"
#include <string.h>

LV_FONT_DECLARE(consolas_20)
LV_FONT_DECLARE(consolas_25)
LV_FONT_DECLARE(consolas_50)

#define METRIC_BOX_WIDTH 165
#define METRIC_BOX_HEIGHT 80

static lv_style_t container_style;
static lv_style_t title_style;
static lv_style_t value_style;
static lv_style_t unit_style;
static bool styles_initialized;

static void init_styles(void)
{
    if(styles_initialized) return;

    lv_style_init(&container_style);
    lv_style_set_bg_color(&container_style, lv_color_make(25, 30, 36));
    lv_style_set_border_width(&container_style, 1);
    lv_style_set_border_color(&container_style, lv_color_make(120, 130, 140));
    lv_style_set_border_opa(&container_style, LV_OPA_50);
    lv_style_set_pad_all(&container_style, 0);

    lv_style_init(&title_style);
    lv_style_set_text_color(&title_style, lv_color_make(200, 200, 0));

    lv_style_init(&value_style);
    lv_style_set_text_color(&value_style, lv_color_white());

    lv_style_init(&unit_style);
    lv_style_set_text_color(&unit_style, lv_color_make(63, 154, 218));

    styles_initialized = true;
}

void metric_box_create(metric_box_t * widget, lv_obj_t * parent, const char * title, const char * unit, int x, int y)
{
    init_styles();

    widget->container = lv_obj_create(parent);
    lv_obj_set_size(widget->container, METRIC_BOX_WIDTH, METRIC_BOX_HEIGHT);
    lv_obj_set_pos(widget->container, x, y);
    lv_obj_add_style(widget->container, &container_style, LV_PART_MAIN);
    lv_obj_remove_flag(widget->container, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t * title_label = lv_label_create(widget->container);
    lv_label_set_text_static(title_label, title);
    lv_obj_set_width(title_label, 165);
    lv_obj_set_pos(title_label, 0, 3);
    lv_obj_set_style_text_font(title_label, &consolas_25, LV_PART_MAIN);
    lv_obj_set_style_text_align(title_label, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
    lv_obj_add_style(title_label, &title_style, LV_PART_MAIN);

    widget->value_label = lv_label_create(widget->container);
    lv_label_set_text_static(widget->value_label, "-");
    lv_obj_set_style_text_font(widget->value_label, &consolas_50, LV_PART_MAIN);
    lv_obj_set_style_text_align(widget->value_label, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN);
    lv_obj_align(widget->value_label, LV_ALIGN_BOTTOM_LEFT, 5, 0);
    lv_obj_add_style(widget->value_label, &value_style, LV_PART_MAIN);

    lv_obj_t * unit_label = lv_label_create(widget->container);
    lv_label_set_text_static(unit_label, unit);
    lv_obj_set_style_text_font(unit_label, &consolas_20, LV_PART_MAIN);
    lv_obj_set_style_text_align(unit_label, LV_TEXT_ALIGN_RIGHT, LV_PART_MAIN);
    lv_obj_align(unit_label, LV_ALIGN_BOTTOM_RIGHT, -5, 0);
    lv_obj_add_style(unit_label, &unit_style, LV_PART_MAIN);
}

void metric_box_set_value(metric_box_t * widget, const _vars * variable)
{
    lv_color_t color = lv_color_make(25, 30, 36);
    if(variable->value < variable->warn_below) color = lv_color_make(4, 66, 212);
    else if(variable->value > variable->warn_over) color = lv_color_make(247, 97, 27);
    if(!widget->initialized || strcmp(widget->last_text, variable->str) != 0) {
        lv_label_set_text_static(widget->value_label, variable->str);
        strncpy(widget->last_text, variable->str, sizeof(widget->last_text));
        widget->last_text[sizeof(widget->last_text) - 1] = '\0';
    }
    if(!widget->initialized || !lv_color_eq(widget->last_color, color)) {
        lv_obj_set_style_bg_color(widget->container, color, LV_PART_MAIN);
        widget->last_color = color;
    }
    widget->initialized = true;
}

void metric_box_get_size(int * width, int * height)
{
    *width = METRIC_BOX_WIDTH;
    *height = METRIC_BOX_HEIGHT;
}