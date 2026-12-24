#include "lambda_hgauge.h"
#include <string.h>

LV_FONT_DECLARE(consolas_25)
LV_FONT_DECLARE(consolas_50)

#define LAMBDA_HGAUGE_MIN 70
#define LAMBDA_HGAUGE_MAX 120
#define LAMBDA_HGAUGE_BAR_X 0
#define LAMBDA_HGAUGE_BAR_THICKNESS 25
#define LAMBDA_HGAUGE_BAR_GAP 10
#define LAMBDA_HGAUGE_TITLE_HEIGHT 20
#define LAMBDA_HGAUGE_COLUMN_WIDTH 140
#define LAMBDA_HGAUGE_COLUMN_GAP 20
#define LAMBDA_HGAUGE_ZONE_LABEL_Y 80
#define LAMBDA_HGAUGE_LAMBDA_BAR_Y 108
#define LAMBDA_HGAUGE_LSU_BAR_Y (LAMBDA_HGAUGE_LAMBDA_BAR_Y + LAMBDA_HGAUGE_BAR_THICKNESS + LAMBDA_HGAUGE_BAR_GAP)
#define LAMBDA_HGAUGE_LABEL_WIDTH 60
#define LAMBDA_HGAUGE_FOOTER_HEIGHT 37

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

static int32_t lambda_to_x(int32_t bar_x, int32_t bar_width, int32_t value)
{
    return bar_x + (value - LAMBDA_HGAUGE_MIN) * bar_width / (LAMBDA_HGAUGE_MAX - LAMBDA_HGAUGE_MIN);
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
    if(value > 1.1) return lv_color_make(30, 30, 255);
    return lv_color_make(230, 0, 0);
}

static void create_zone(lv_obj_t * parent, int32_t bar_x, int32_t bar_width, int32_t bar_y, int32_t min, int32_t max, lv_color_t color)
{
    lv_obj_t * zone = lv_obj_create(parent);
    lv_obj_set_size(zone, lambda_to_x(bar_x, bar_width, max) - lambda_to_x(bar_x, bar_width, min), LAMBDA_HGAUGE_BAR_THICKNESS);
    lv_obj_set_pos(zone, lambda_to_x(bar_x, bar_width, min), bar_y);
    lv_obj_set_style_bg_color(zone, color, LV_PART_MAIN);
    lv_obj_set_style_bg_opa(zone, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_border_width(zone, 0, LV_PART_MAIN);
    lv_obj_set_style_radius(zone, 0, LV_PART_MAIN);
    lv_obj_set_style_pad_all(zone, 0, LV_PART_MAIN);
    lv_obj_remove_flag(zone, LV_OBJ_FLAG_SCROLLABLE);
}

static void create_bar(lv_obj_t * parent, int32_t bar_x, int32_t bar_width, int32_t bar_y)
{
    create_zone(parent, bar_x, bar_width, bar_y, 70, 80, lv_color_make(210, 35, 0));
    create_zone(parent, bar_x, bar_width, bar_y, 80, 85, lv_color_make(247, 97, 27));
    create_zone(parent, bar_x, bar_width, bar_y, 85, 90, lv_color_make(0, 190, 70));
    create_zone(parent, bar_x, bar_width, bar_y, 90, 95, lv_color_make(0, 190, 70));
    create_zone(parent, bar_x, bar_width, bar_y, 95, 100, lv_color_make(0, 200, 90));
    create_zone(parent, bar_x, bar_width, bar_y, 100, 105, lv_color_make(0, 200, 90));
    create_zone(parent, bar_x, bar_width, bar_y, 105, 110, lv_color_make(30, 130, 220));
    create_zone(parent, bar_x, bar_width, bar_y, 110, 120, lv_color_make(30, 30, 255));
}

static void create_channel(lambda_hgauge_channel_t * channel, lv_obj_t * parent, const char * title, int32_t column_x, int32_t column_width, int32_t bar_x, int32_t bar_width, int32_t bar_y)
{
    create_label(parent, title, column_x, 0, column_width, lv_color_make(200, 200, 0));

    channel->value_label = lv_label_create(parent);
    lv_label_set_text_static(channel->value_label, "-");
    lv_obj_set_width(channel->value_label, column_width);
    lv_obj_set_pos(channel->value_label, column_x, LAMBDA_HGAUGE_TITLE_HEIGHT);
    lv_obj_set_style_text_font(channel->value_label, &consolas_50, LV_PART_MAIN);
    lv_obj_set_style_text_color(channel->value_label, lv_color_white(), LV_PART_MAIN);
    lv_obj_set_style_text_align(channel->value_label, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);

    create_bar(parent, bar_x, bar_width, bar_y);

    channel->marker_points[0] = (lv_point_precise_t){lambda_to_x(bar_x, bar_width, 100), bar_y - 6};
    channel->marker_points[1] = (lv_point_precise_t){lambda_to_x(bar_x, bar_width, 100), bar_y + LAMBDA_HGAUGE_BAR_THICKNESS + 6};
    channel->marker = lv_line_create(parent);
    lv_line_set_points_mutable(channel->marker, channel->marker_points, 2);
    lv_obj_set_style_line_color(channel->marker, lv_color_white(), LV_PART_MAIN);
    lv_obj_set_style_line_width(channel->marker, 5, LV_PART_MAIN);
}

void lambda_hgauge_create(lambda_hgauge_t * widget, lv_obj_t * parent, int x, int y, int32_t size)
{
    init_style();
    lv_color_t rich_color = lv_color_make(247, 97, 27);
    lv_color_t lean_color = lv_color_make(4, 66, 212);

    int32_t bar_x = LAMBDA_HGAUGE_BAR_X;
    int32_t container_height = LAMBDA_HGAUGE_LSU_BAR_Y + LAMBDA_HGAUGE_BAR_THICKNESS + LAMBDA_HGAUGE_FOOTER_HEIGHT;

    widget->bar_x = bar_x;
    widget->bar_width = size;

    lv_obj_t * container = lv_obj_create(parent);
    lv_obj_set_size(container, bar_x + size, container_height);
    lv_obj_set_pos(container, x, y);
    lv_obj_add_style(container, &container_style, LV_PART_MAIN);
    lv_obj_remove_flag(container, LV_OBJ_FLAG_SCROLLABLE);

    create_channel(&widget->lambda, container, "LAMBDA", bar_x + size / 2 - LAMBDA_HGAUGE_COLUMN_GAP / 2 - LAMBDA_HGAUGE_COLUMN_WIDTH, LAMBDA_HGAUGE_COLUMN_WIDTH, bar_x, size, LAMBDA_HGAUGE_LAMBDA_BAR_Y);
    create_channel(&widget->lsu, container, "LSU49", bar_x + size / 2 + LAMBDA_HGAUGE_COLUMN_GAP / 2, LAMBDA_HGAUGE_COLUMN_WIDTH, bar_x, size, LAMBDA_HGAUGE_LSU_BAR_Y);

    create_label(container, "RICH", lambda_to_x(bar_x, size, 75) - 25, LAMBDA_HGAUGE_ZONE_LABEL_Y, LAMBDA_HGAUGE_LABEL_WIDTH, rich_color);
    create_label(container, "LEAN", lambda_to_x(bar_x, size, 115) - 25, LAMBDA_HGAUGE_ZONE_LABEL_Y, LAMBDA_HGAUGE_LABEL_WIDTH, lean_color);
    create_label(container, "0.70", lambda_to_x(bar_x, size, 73) - 25, LAMBDA_HGAUGE_LSU_BAR_Y + LAMBDA_HGAUGE_BAR_THICKNESS + 4, LAMBDA_HGAUGE_LABEL_WIDTH, lv_color_white());
    create_label(container, "1.20", lambda_to_x(bar_x, size, 116) - 25, LAMBDA_HGAUGE_LSU_BAR_Y + LAMBDA_HGAUGE_BAR_THICKNESS + 4, LAMBDA_HGAUGE_LABEL_WIDTH, lv_color_white());
}

static void set_channel(lambda_hgauge_channel_t * channel, int32_t bar_x, int32_t bar_width, double value, const char * text)
{
    int32_t scaled_value = (int32_t)(value * 100.0 + 0.5);
    scaled_value = LV_CLAMP(LAMBDA_HGAUGE_MIN, scaled_value, LAMBDA_HGAUGE_MAX);
    int32_t marker_x = lambda_to_x(bar_x, bar_width, scaled_value);
    lv_color_t color = value == 1.0 ? lv_color_white() : lambda_color(value);
    if(!channel->initialized || marker_x != channel->last_marker_x) {
        channel->marker_points[0].x = marker_x;
        channel->marker_points[1].x = marker_x;
        lv_line_set_points_mutable(channel->marker, channel->marker_points, 2);
        channel->last_marker_x = marker_x;
    }
    if(!channel->initialized || strcmp(channel->last_text, text) != 0) {
        lv_label_set_text(channel->value_label, text);
        strncpy(channel->last_text, text, sizeof(channel->last_text));
        channel->last_text[sizeof(channel->last_text) - 1] = '\0';
    }
    if(!channel->initialized || !lv_color_eq(channel->last_color, color)) {
        lv_obj_set_style_text_color(channel->value_label, color, LV_PART_MAIN);
        channel->last_color = color;
    }
    channel->initialized = true;
}

void lambda_hgauge_set_values(lambda_hgauge_t * widget, double lambda_value, const char * lambda_text, double lsu_value, const char * lsu_text)
{
    set_channel(&widget->lambda, widget->bar_x, widget->bar_width, lambda_value, lambda_text);
    set_channel(&widget->lsu, widget->bar_x, widget->bar_width, lsu_value, lsu_text);
}

