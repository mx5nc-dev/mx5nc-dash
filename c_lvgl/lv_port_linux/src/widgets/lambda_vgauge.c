#include "lambda_vgauge.h"
#include <string.h>

LV_FONT_DECLARE(consolas_25)
LV_FONT_DECLARE(consolas_35)

#define LAMBDA_VGAUGE_MIN 70
#define LAMBDA_VGAUGE_MAX 120
#define LAMBDA_VGAUGE_BAR_X 15
#define LAMBDA_VGAUGE_BAR_THICKNESS 15
#define LAMBDA_VGAUGE_TITLE_HEIGHT 27
#define LAMBDA_VGAUGE_VALUE_HEIGHT 37
#define LAMBDA_VGAUGE_BAR_Y (LAMBDA_VGAUGE_TITLE_HEIGHT + LAMBDA_VGAUGE_VALUE_HEIGHT + 8)
#define LAMBDA_VGAUGE_LABEL_X (LAMBDA_VGAUGE_BAR_X + LAMBDA_VGAUGE_BAR_THICKNESS + 5)
#define LAMBDA_VGAUGE_LABEL_WIDTH 80
#define LAMBDA_VGAUGE_CONTAINER_WIDTH (LAMBDA_VGAUGE_LABEL_X + LAMBDA_VGAUGE_LABEL_WIDTH)
#define LAMBDA_VGAUGE_FOOTER_HEIGHT 50

static lv_style_t container_style;
static bool style_initialized;

static void init_style(void)
{
    if(style_initialized) return;
    lv_style_init(&container_style);
    lv_style_set_bg_opa(&container_style, LV_OPA_TRANSP);
    lv_style_set_border_width(&container_style, 1);
    lv_style_set_border_color(&container_style, lv_color_make(70, 70, 70));
    lv_style_set_pad_all(&container_style, 0);
    style_initialized = true;
}

static lv_obj_t * create_label(lv_obj_t * parent, const char * text, int x, int y, int width, lv_color_t color)
{
    lv_obj_t * label = lv_label_create(parent);
    lv_label_set_text_static(label, text);
    lv_obj_set_pos(label, x, y);
    lv_obj_set_width(label, width);
    lv_obj_set_style_text_font(label, &consolas_25, LV_PART_MAIN);
    lv_obj_set_style_text_color(label, color, LV_PART_MAIN);
    lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
    return label;
}

static int32_t lambda_to_y(int32_t bar_y, int32_t bar_height, int32_t value)
{
    return bar_y + (LAMBDA_VGAUGE_MAX - value) * bar_height / (LAMBDA_VGAUGE_MAX - LAMBDA_VGAUGE_MIN);
}

static lv_color_t lambda_color(double value)
{
    if(value < 0.70) return lv_color_make(150, 20, 0);
    if(value < 0.80) return lv_color_make(210, 35, 0);
    if(value < 0.85) return lv_color_make(247, 97, 27);
    if(value < 0.90) return lv_color_make(0, 190, 70);
    if(value < 0.95) return lv_color_make(0, 190, 70);
    if(value <= 1.05) return lv_color_make(0, 200, 90);
    if(value <= 1.10) return lv_color_make(30, 130, 220);
    if(value <= 1.20) return lv_color_make(247, 97, 27);
    return lv_color_make(230, 0, 0);
}

static lv_obj_t * create_zone(lv_obj_t * parent, int32_t bar_y, int32_t bar_height, int32_t min, int32_t max, lv_color_t color)
{
    lv_obj_t * zone = lv_obj_create(parent);
    lv_obj_set_size(zone, LAMBDA_VGAUGE_BAR_THICKNESS, lambda_to_y(bar_y, bar_height, min) - lambda_to_y(bar_y, bar_height, max));
    lv_obj_set_pos(zone, LAMBDA_VGAUGE_BAR_X, lambda_to_y(bar_y, bar_height, max));
    lv_obj_set_style_bg_color(zone, color, LV_PART_MAIN);
    lv_obj_set_style_bg_opa(zone, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_border_width(zone, 0, LV_PART_MAIN);
    lv_obj_set_style_radius(zone, 0, LV_PART_MAIN);
    lv_obj_set_style_pad_all(zone, 0, LV_PART_MAIN);
    lv_obj_remove_flag(zone, LV_OBJ_FLAG_SCROLLABLE);
    return zone;
}

void lambda_vgauge_create(lambda_vgauge_t * widget, lv_obj_t * parent, int x, int y, int32_t size)
{
    init_style();
    lv_color_t rich_color = lv_color_make(247, 97, 27);
    lv_color_t lean_color = lv_color_make(4, 66, 212);

    int32_t bar_y = LAMBDA_VGAUGE_BAR_Y;
    int32_t container_width = LAMBDA_VGAUGE_CONTAINER_WIDTH;
    int32_t container_height = bar_y + size + LAMBDA_VGAUGE_FOOTER_HEIGHT;

    widget->bar_height = size;

    lv_obj_t * container = lv_obj_create(parent);
    lv_obj_set_size(container, container_width, container_height);
    lv_obj_set_pos(container, x, y);
    lv_obj_add_style(container, &container_style, LV_PART_MAIN);
    lv_obj_remove_flag(container, LV_OBJ_FLAG_SCROLLABLE);

    create_label(container, "LAMBDA", 0, 0, container_width, lv_color_make(200, 200, 0));

    widget->value_label = lv_label_create(container);
    lv_label_set_text_static(widget->value_label, "-");
    lv_obj_set_width(widget->value_label, container_width);
    lv_obj_set_pos(widget->value_label, 0, LAMBDA_VGAUGE_TITLE_HEIGHT);
    lv_obj_set_style_text_font(widget->value_label, &consolas_35, LV_PART_MAIN);
    lv_obj_set_style_text_color(widget->value_label, lv_color_white(), LV_PART_MAIN);
    lv_obj_set_style_text_align(widget->value_label, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);

    create_zone(container, bar_y, size, 110, 120, lv_color_make(247, 97, 27));
    create_zone(container, bar_y, size, 105, 110, lv_color_make(30, 130, 220));
    create_zone(container, bar_y, size, 100, 105, lv_color_make(0, 200, 90));
    create_zone(container, bar_y, size, 95, 100, lv_color_make(0, 200, 90));
    create_zone(container, bar_y, size, 90, 95, lv_color_make(0, 190, 70));
    create_zone(container, bar_y, size, 85, 90, lv_color_make(0, 190, 70));
    create_zone(container, bar_y, size, 80, 85, rich_color);
    create_zone(container, bar_y, size, 70, 80, lv_color_make(210, 35, 0));

    create_label(container, "1.20", LAMBDA_VGAUGE_LABEL_X, lambda_to_y(bar_y, size, 120) - 14, LAMBDA_VGAUGE_LABEL_WIDTH, lv_color_white());
    create_label(container, "1.00", LAMBDA_VGAUGE_LABEL_X, lambda_to_y(bar_y, size, 100) - 14, LAMBDA_VGAUGE_LABEL_WIDTH, lv_color_white());
    create_label(container, "0.70", LAMBDA_VGAUGE_LABEL_X, lambda_to_y(bar_y, size, 70) - 14, LAMBDA_VGAUGE_LABEL_WIDTH, lv_color_white());
    create_label(container, "LEAN", LAMBDA_VGAUGE_LABEL_X, lambda_to_y(bar_y, size, 114) - 14, LAMBDA_VGAUGE_LABEL_WIDTH, lean_color);
    create_label(container, "RICH", LAMBDA_VGAUGE_LABEL_X, lambda_to_y(bar_y, size, 88) - 14, LAMBDA_VGAUGE_LABEL_WIDTH, rich_color);

    widget->marker_points[0] = (lv_point_precise_t){5, lambda_to_y(bar_y, size, 100)};
    widget->marker_points[1] = (lv_point_precise_t){LAMBDA_VGAUGE_BAR_X + LAMBDA_VGAUGE_BAR_THICKNESS + 10, lambda_to_y(bar_y, size, 100)};
    widget->marker = lv_line_create(container);
    lv_line_set_points_mutable(widget->marker, widget->marker_points, 2);
    lv_obj_set_style_line_color(widget->marker, lv_color_white(), LV_PART_MAIN);
    lv_obj_set_style_line_width(widget->marker, 5, LV_PART_MAIN);
}

void lambda_vgauge_set_value(lambda_vgauge_t * widget, double value, const char * text)
{
    int32_t scaled_value = (int32_t)(value * 100.0 + 0.5);
    scaled_value = LV_CLAMP(LAMBDA_VGAUGE_MIN, scaled_value, LAMBDA_VGAUGE_MAX);
    int32_t marker_y = lambda_to_y(LAMBDA_VGAUGE_BAR_Y, widget->bar_height, scaled_value);
    lv_color_t color = value == 1.0 ? lv_color_white() : lambda_color(value);
    if(!widget->initialized || marker_y != widget->last_marker_y) {
        widget->marker_points[0].y = marker_y;
        widget->marker_points[1].y = marker_y;
        lv_line_set_points_mutable(widget->marker, widget->marker_points, 2);
        widget->last_marker_y = marker_y;
    }
    if(!widget->initialized || strcmp(widget->last_text, text) != 0) {
        lv_label_set_text_static(widget->value_label, text);
        strncpy(widget->last_text, text, sizeof(widget->last_text));
        widget->last_text[sizeof(widget->last_text) - 1] = '\0';
    }
    if(!widget->initialized || !lv_color_eq(widget->last_color, color)) {
        lv_obj_set_style_text_color(widget->value_label, color, LV_PART_MAIN);
        widget->last_color = color;
    }
    widget->initialized = true;
}


