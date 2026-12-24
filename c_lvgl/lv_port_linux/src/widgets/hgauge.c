#include "hgauge.h"
#include <stdio.h>
#include <string.h>

LV_FONT_DECLARE(consolas_25)
LV_FONT_DECLARE(consolas_35)

#define HGAUGE_BAR_Y 35
#define HGAUGE_BAR_HEIGHT 25
#define HGAUGE_SCALE_MAX 1000

static lv_style_t container_style;
static bool style_initialized;

static void init_style(void)
{
    if(style_initialized) return;
    lv_style_init(&container_style);
    lv_style_set_bg_opa(&container_style, LV_OPA_TRANSP);
    lv_style_set_border_width(&container_style, 0);
    lv_style_set_border_color(&container_style, lv_color_make(150, 150, 150));
    lv_style_set_border_opa(&container_style, LV_OPA_COVER);
    lv_style_set_radius(&container_style, 0);
    lv_style_set_pad_all(&container_style, 0);
    style_initialized = true;
}

static lv_obj_t * create_label(lv_obj_t * parent, const char * text, int x, int y, int width, const lv_font_t * font, lv_text_align_t align, lv_color_t color)
{
    lv_obj_t * label = lv_label_create(parent);
    lv_label_set_text(label, text);
    lv_obj_set_pos(label, x, y);
    lv_obj_set_width(label, width);
    lv_obj_set_style_text_font(label, font, LV_PART_MAIN);
    lv_obj_set_style_text_align(label, align, LV_PART_MAIN);
    lv_obj_set_style_text_color(label, color, LV_PART_MAIN);
    return label;
}

static lv_color_t get_value_color(const _vars * variable)
{
    if(variable->arc_mode == LV_ARC_MODE_SYMMETRICAL) {
        if(variable->value < variable->center - variable->tolerance) return variable->color_below;
        if(variable->value > variable->center + variable->tolerance) return variable->color_over;
    }
    else {
        if(variable->value < variable->warn_below) return variable->color_below;
        if(variable->value > variable->warn_over) return variable->color_over;
    }

    return variable->color;
}

void hgauge_create(hgauge_t * widget, lv_obj_t * parent, int x, int y, int width, const _vars * variable)
{
    init_style();
    widget->min = variable->min;
    widget->center = variable->center;
    widget->max = variable->max;
    widget->centered = variable->center > variable->min && variable->center < variable->max;

    lv_obj_t * container = lv_obj_create(parent);
    lv_obj_set_size(container, width, HGAUGE_HEIGHT);
    lv_obj_set_pos(container, x, y);
    lv_obj_add_style(container, &container_style, LV_PART_MAIN);
    lv_obj_remove_flag(container, LV_OBJ_FLAG_SCROLLABLE);

    create_label(container, variable->name, 0, 0, width / 2, &consolas_25, LV_TEXT_ALIGN_LEFT, lv_color_make(200, 200, 0));
    widget->value_label = create_label(container, "-", width / 2, 2, width / 2, &consolas_35, LV_TEXT_ALIGN_RIGHT, lv_color_white());

    widget->bar = lv_bar_create(container);
    lv_obj_set_size(widget->bar, width, HGAUGE_BAR_HEIGHT);
    lv_obj_set_pos(widget->bar, 0, HGAUGE_BAR_Y);
    lv_bar_set_range(widget->bar, 0, HGAUGE_SCALE_MAX);
    if(widget->centered) {
        int32_t center_value = (int32_t)((widget->center - widget->min) * HGAUGE_SCALE_MAX / (widget->max - widget->min));
        lv_bar_set_mode(widget->bar, LV_BAR_MODE_RANGE);
        lv_bar_set_value(widget->bar, center_value, LV_ANIM_OFF);
        lv_bar_set_start_value(widget->bar, center_value, LV_ANIM_OFF);
    }
    lv_obj_set_style_bg_color(widget->bar, lv_color_make(45, 45, 45), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(widget->bar, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_radius(widget->bar, 0, LV_PART_MAIN);
    lv_obj_set_style_bg_color(widget->bar, variable->color, LV_PART_INDICATOR);
    lv_obj_set_style_radius(widget->bar, 0, LV_PART_INDICATOR);

    char min_text[16];
    char max_text[16];
    snprintf(min_text, sizeof(min_text), "%.4g", variable->min);
    snprintf(max_text, sizeof(max_text), "%.4g", variable->max);
    create_label(container, min_text, 0, 57, width / 2, &consolas_25, LV_TEXT_ALIGN_LEFT, lv_color_make(150, 150, 150));
    create_label(container, max_text, width / 2, 57, width / 2, &consolas_25, LV_TEXT_ALIGN_RIGHT, lv_color_make(150, 150, 150));
}

void hgauge_set_value(hgauge_t * widget, const _vars * variable)
{
    double range = widget->max - widget->min;
    double clamped_value = LV_CLAMP(widget->min, variable->value, widget->max);
    int32_t bar_value = range > 0.0 ? (int32_t)((clamped_value - widget->min) * HGAUGE_SCALE_MAX / range) : 0;
    lv_color_t color = get_value_color(variable);
    int32_t start_value = widget->centered ? (int32_t)((widget->center - widget->min) * HGAUGE_SCALE_MAX / range) : 0;
    char expected_text[sizeof(variable->str) + sizeof(variable->unit)];
    snprintf(expected_text, sizeof(expected_text), "%s%s", variable->str, variable->unit);

    if(!widget->value_initialized || bar_value != widget->last_value ||
       (widget->centered && start_value != widget->last_start_value)) {
        if(widget->centered) {
            int32_t center_value = start_value;
            if(bar_value <= center_value) {
                lv_bar_set_start_value(widget->bar, bar_value, LV_ANIM_OFF);
                lv_bar_set_value(widget->bar, center_value, LV_ANIM_OFF);
            }
            else {
                lv_bar_set_value(widget->bar, bar_value, LV_ANIM_OFF);
                lv_bar_set_start_value(widget->bar, center_value, LV_ANIM_OFF);
            }
        }
        else {
            lv_bar_set_value(widget->bar, bar_value, LV_ANIM_OFF);
        }
        widget->last_value = bar_value;
        widget->last_start_value = start_value;
    }

    if(!widget->value_initialized || !lv_color_eq(color, widget->last_color)) {
        lv_obj_set_style_bg_color(widget->bar, color, LV_PART_INDICATOR);
        lv_obj_set_style_text_color(widget->value_label, color, LV_PART_MAIN);
        widget->last_color = color;
    }

    if(!widget->value_initialized || strcmp(lv_label_get_text(widget->value_label), expected_text) != 0) {
        lv_label_set_text_fmt(widget->value_label, "%s%s", variable->str, variable->unit);
    }

    widget->value_initialized = true;
}