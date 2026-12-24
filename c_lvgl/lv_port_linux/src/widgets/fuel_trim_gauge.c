#include "fuel_trim_gauge.h"
#include <stdio.h>
#include <string.h>

LV_FONT_DECLARE(consolas_25)
LV_FONT_DECLARE(consolas_35)
LV_FONT_DECLARE(consolas_50)

#define FUEL_TRIM_MIN -25.0
#define FUEL_TRIM_MAX 25.0
#define FUEL_TRIM_TOLERANCE 8.0
#define FUEL_TRIM_BAR_X 0
#define FUEL_TRIM_BAR_Y 72
#define FUEL_TRIM_GAUGE_WIDTH 200
#define FUEL_TRIM_BAR_WIDTH FUEL_TRIM_GAUGE_WIDTH
#define FUEL_TRIM_BAR_HEIGHT 25
#define FUEL_TRIM_GAUGE_HEIGHT 110

static lv_style_t container_style;
static bool style_initialized;

static void init_style(void)
{
    if(style_initialized) return;
    lv_style_init(&container_style);
    lv_style_set_bg_opa(&container_style, LV_OPA_TRANSP);
    lv_style_set_border_width(&container_style, 0);
    lv_style_set_border_color(&container_style, lv_color_make(70, 70, 70));
    lv_style_set_pad_all(&container_style, 0);
    style_initialized = true;
}

static lv_obj_t * create_label(lv_obj_t * parent, const char * text, int x, int y, int width, const lv_font_t * font, lv_text_align_t align, lv_color_t color)
{
    lv_obj_t * label = lv_label_create(parent);
    lv_label_set_text_static(label, text);
    lv_obj_set_pos(label, x, y);
    lv_obj_set_width(label, width);
    lv_obj_set_style_text_font(label, font, LV_PART_MAIN);
    lv_obj_set_style_text_align(label, align, LV_PART_MAIN);
    lv_obj_set_style_text_color(label, color, LV_PART_MAIN);
    return label;
}

static int32_t fuel_trim_to_x(double value)
{
    double clamped_value = LV_CLAMP(FUEL_TRIM_MIN, value, FUEL_TRIM_MAX);
    return FUEL_TRIM_BAR_X + (int32_t)((clamped_value - FUEL_TRIM_MIN) * FUEL_TRIM_BAR_WIDTH / (FUEL_TRIM_MAX - FUEL_TRIM_MIN));
}

static void create_zone(lv_obj_t * parent, double min, double max, lv_color_t color)
{
    int32_t zone_x = fuel_trim_to_x(min);
    lv_obj_t * zone = lv_obj_create(parent);
    lv_obj_set_size(zone, fuel_trim_to_x(max) - zone_x, FUEL_TRIM_BAR_HEIGHT);
    lv_obj_set_pos(zone, zone_x, FUEL_TRIM_BAR_Y);
    lv_obj_set_style_bg_color(zone, color, LV_PART_MAIN);
    lv_obj_set_style_bg_opa(zone, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_border_width(zone, 0, LV_PART_MAIN);
    lv_obj_set_style_radius(zone, 0, LV_PART_MAIN);
    lv_obj_set_style_pad_all(zone, 0, LV_PART_MAIN);
    lv_obj_remove_flag(zone, LV_OBJ_FLAG_SCROLLABLE);
}

void fuel_trim_gauge_create(fuel_trim_gauge_t * widget, lv_obj_t * parent, int x, int y)
{
    init_style();
    lv_obj_t * container = lv_obj_create(parent);
    lv_obj_set_size(container, FUEL_TRIM_GAUGE_WIDTH, FUEL_TRIM_GAUGE_HEIGHT);
    lv_obj_set_pos(container, x, y);
    lv_obj_add_style(container, &container_style, LV_PART_MAIN);
    lv_obj_remove_flag(container, LV_OBJ_FLAG_SCROLLABLE);
    create_label(container, "FUEL TRIM", 0, 0, FUEL_TRIM_GAUGE_WIDTH, &consolas_25, LV_TEXT_ALIGN_CENTER, lv_color_make(200, 200, 0));
    widget->value_label = create_label(container, "-", 0, 20, FUEL_TRIM_GAUGE_WIDTH, &consolas_50, LV_TEXT_ALIGN_CENTER, lv_color_white());
    create_zone(container, FUEL_TRIM_MIN, -FUEL_TRIM_TOLERANCE, lv_color_make(247, 97, 27));
    create_zone(container, -FUEL_TRIM_TOLERANCE, FUEL_TRIM_TOLERANCE, lv_color_make(0, 200, 90));
    create_zone(container, FUEL_TRIM_TOLERANCE, FUEL_TRIM_MAX, lv_color_make(247, 97, 27));
    int32_t marker_x = fuel_trim_to_x(0.0);
    widget->marker_points[0] = (lv_point_precise_t){marker_x, FUEL_TRIM_BAR_Y - 6};
    widget->marker_points[1] = (lv_point_precise_t){marker_x, FUEL_TRIM_BAR_Y + FUEL_TRIM_BAR_HEIGHT + 6};
    widget->marker = lv_line_create(container);
    lv_line_set_points_mutable(widget->marker, widget->marker_points, 2);
    lv_obj_set_style_line_color(widget->marker, lv_color_white(), LV_PART_MAIN);
    lv_obj_set_style_line_width(widget->marker, 5, LV_PART_MAIN);
}

void fuel_trim_gauge_set_value(fuel_trim_gauge_t * widget, const _vars * variable)
{
    int32_t marker_x = fuel_trim_to_x(variable->value);
    lv_color_t color = variable->value < -FUEL_TRIM_TOLERANCE || variable->value > FUEL_TRIM_TOLERANCE ? lv_color_make(247, 97, 27) : lv_color_make(0, 200, 90);
    char expected_text[sizeof(widget->last_text)];
    snprintf(expected_text, sizeof(expected_text), "%s%s", variable->str, variable->unit);
    if(!widget->initialized || marker_x != widget->last_marker_x) {
        widget->marker_points[0].x = marker_x;
        widget->marker_points[1].x = marker_x;
        lv_line_set_points_mutable(widget->marker, widget->marker_points, 2);
        widget->last_marker_x = marker_x;
    }
    if(!widget->initialized || strcmp(widget->last_text, expected_text) != 0) {
        lv_label_set_text_fmt(widget->value_label, "%s%s", variable->str, variable->unit);
        strncpy(widget->last_text, expected_text, sizeof(widget->last_text));
        widget->last_text[sizeof(widget->last_text) - 1] = '\0';
    }
    if(!widget->initialized || !lv_color_eq(widget->last_color, color)) {
        lv_obj_set_style_text_color(widget->value_label, color, LV_PART_MAIN);
        widget->last_color = color;
    }
    widget->initialized = true;
}