#include "rpm_gauge.h"
#include <string.h>

LV_FONT_DECLARE(consolas_25)
LV_FONT_DECLARE(consolas_35)
LV_FONT_DECLARE(consolas_50)

#define RPM_GAUGE_BASE_SIZE 580

static lv_style_t indicator_style;
static lv_style_t minor_ticks_style;
static lv_style_t main_line_style;
static lv_style_t title_style;
static lv_style_t value_style;
static bool styles_initialized;

static int32_t scale_dimension(int32_t value, int32_t size)
{
    int32_t scaled = (value * size + RPM_GAUGE_BASE_SIZE / 2) / RPM_GAUGE_BASE_SIZE;
    return scaled > 0 ? scaled : 1;
}

static void init_styles(void)
{
    if(styles_initialized) return;

    lv_style_init(&indicator_style);
    lv_style_set_text_color(&indicator_style, lv_color_black());
    lv_style_set_line_color(&indicator_style, lv_color_black());

    lv_style_init(&minor_ticks_style);
    lv_style_set_line_color(&minor_ticks_style, lv_color_black());

    lv_style_init(&main_line_style);
    lv_style_set_arc_color(&main_line_style, lv_color_black());

    lv_style_init(&title_style);
    lv_style_set_text_color(&title_style, lv_color_make(148, 143, 0));

    lv_style_init(&value_style);
    lv_style_set_text_color(&value_style, lv_color_white());
    lv_style_set_border_width(&value_style, 2);
    lv_style_set_border_color(&value_style, lv_color_make(148, 143, 0));

    styles_initialized = true;
}

void rpm_gauge_create(rpm_gauge_t * widget, lv_obj_t * parent, int x, int y, int32_t size)
{
    static const char * labels[] = {"0", "1", "2", "3", "4", "5", "6", "7", "8", NULL};
    const lv_font_t * scale_font = size < 500 ? &consolas_35 : &consolas_50;
    const lv_font_t * title_font = size < 500 ? &consolas_25 : &consolas_35;
    const lv_font_t * value_font = size < 500 ? &consolas_35 : &consolas_50;
    int32_t background_size = scale_dimension(528, size);
    int32_t scale_size = scale_dimension(500, size);
    int32_t red_zone_size = scale_dimension(520, size);
    int32_t gauge_offset = (size - scale_size) / 2;
    init_styles();

    lv_obj_t * outer_ring = lv_arc_create(parent);
    lv_obj_set_size(outer_ring, size, size);
    lv_obj_set_pos(outer_ring, x, y);
    lv_arc_set_rotation(outer_ring, 0);
    lv_arc_set_bg_angles(outer_ring, 0, 360);
    lv_obj_remove_style(outer_ring, NULL, LV_PART_KNOB);
    lv_obj_remove_flag(outer_ring, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_style_arc_color(outer_ring, lv_color_make(150, 150, 150), LV_PART_MAIN);
    lv_arc_set_value(outer_ring, 0);

    lv_obj_t * background = lv_arc_create(parent);
    lv_obj_set_size(background, background_size, background_size);
    lv_obj_set_pos(background, x + (size - background_size) / 2, y + (size - background_size) / 2);
    lv_arc_set_rotation(background, 80);
    lv_arc_set_bg_angles(background, 0, 290);
    lv_obj_remove_style(background, NULL, LV_PART_KNOB);
    lv_obj_remove_flag(background, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_style_arc_width(background, scale_dimension(90, size), LV_PART_MAIN);
    lv_obj_set_style_arc_color(background, lv_color_make(148, 143, 0), LV_PART_MAIN);
    lv_obj_set_style_arc_rounded(background, false, LV_PART_MAIN);
    lv_arc_set_value(background, 0);

    widget->scale = lv_scale_create(parent);
    lv_obj_set_size(widget->scale, scale_size, scale_size);
    lv_obj_set_pos(widget->scale, x + gauge_offset, y + gauge_offset);
    lv_obj_add_flag(widget->scale, LV_OBJ_FLAG_OVERFLOW_VISIBLE);
    lv_scale_set_label_show(widget->scale, true);
    lv_scale_set_mode(widget->scale, LV_SCALE_MODE_ROUND_INNER);
    lv_obj_set_style_translate_x(widget->scale, -scale_dimension(10, size), LV_PART_INDICATOR);
    lv_scale_set_angle_range(widget->scale, 270);
    lv_scale_set_rotation(widget->scale, 90);
    lv_scale_set_total_tick_count(widget->scale, 33);
    lv_scale_set_major_tick_every(widget->scale, 4);
    lv_obj_set_style_length(widget->scale, scale_dimension(20, size), LV_PART_ITEMS);
    lv_obj_set_style_length(widget->scale, scale_dimension(25, size), LV_PART_INDICATOR);
    lv_scale_set_range(widget->scale, 0, 8000);
    lv_scale_set_text_src(widget->scale, labels);
    lv_obj_add_style(widget->scale, &indicator_style, LV_PART_INDICATOR);
    lv_obj_add_style(widget->scale, &minor_ticks_style, LV_PART_ITEMS);
    lv_obj_add_style(widget->scale, &main_line_style, LV_PART_MAIN);
    lv_obj_set_style_text_font(widget->scale, scale_font, LV_PART_INDICATOR);
    lv_obj_set_style_line_width(widget->scale, scale_dimension(8, size), LV_PART_INDICATOR);
    lv_obj_set_style_line_width(widget->scale, scale_dimension(4, size), LV_PART_ITEMS);
    lv_obj_set_style_arc_width(widget->scale, scale_dimension(14, size), LV_PART_MAIN);

    widget->needle = lv_line_create(widget->scale);
    lv_obj_set_style_line_width(widget->needle, scale_dimension(8, size), LV_PART_MAIN);
    lv_obj_set_style_line_rounded(widget->needle, true, LV_PART_MAIN);
    lv_obj_set_style_line_color(widget->needle, lv_color_make(255, 0, 0), LV_PART_MAIN);

    lv_obj_t * red_zone = lv_arc_create(widget->scale);
    lv_obj_set_size(red_zone, red_zone_size, red_zone_size);
    lv_obj_center(red_zone);
    lv_arc_set_rotation(red_zone, 300);
    lv_arc_set_bg_angles(red_zone, 0, 60);
    lv_obj_remove_style(red_zone, NULL, LV_PART_KNOB);
    lv_obj_remove_flag(red_zone, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_style_arc_color(red_zone, lv_color_make(230, 0, 0), LV_PART_MAIN);
    lv_obj_set_style_arc_rounded(red_zone, false, LV_PART_MAIN);
    lv_obj_set_style_arc_width(red_zone, scale_dimension(30, size), LV_PART_MAIN);
    lv_arc_set_value(red_zone, 0);

    widget->arc = lv_arc_create(widget->scale);
    lv_obj_set_size(widget->arc, scale_size, scale_size);
    lv_arc_set_range(widget->arc, 0, 8000);
    lv_arc_set_rotation(widget->arc, 90);
    lv_arc_set_bg_angles(widget->arc, 0, 270);
    lv_obj_remove_style(widget->arc, NULL, LV_PART_KNOB);
    lv_obj_remove_flag(widget->arc, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_center(widget->arc);
    lv_obj_set_style_arc_color(widget->arc, lv_color_black(), LV_PART_MAIN);
    lv_obj_set_style_arc_color(widget->arc, lv_color_make(0, 255, 0), LV_PART_INDICATOR);
    lv_obj_move_foreground(widget->needle);

    lv_obj_t * title = lv_label_create(parent);
    lv_label_set_text_static(title, "RPM");
    lv_obj_set_style_text_font(title, title_font, LV_PART_MAIN);
    lv_obj_set_pos(title, x + scale_dimension(338, size), y + scale_dimension(351, size));
    lv_obj_set_style_text_align(title, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
    lv_obj_add_style(title, &title_style, LV_PART_MAIN);

    widget->value_label = lv_label_create(parent);
    lv_label_set_text_static(widget->value_label, "-");
    lv_obj_set_style_text_font(widget->value_label, value_font, LV_PART_MAIN);
    lv_obj_set_pos(widget->value_label, x + scale_dimension(338, size), y + scale_dimension(389, size));
    lv_obj_set_width(widget->value_label, scale_dimension(160, size));
    lv_obj_set_style_pad_all(widget->value_label, scale_dimension(5, size), LV_PART_MAIN);
    lv_obj_set_style_text_align(widget->value_label, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
    lv_obj_add_style(widget->value_label, &value_style, LV_PART_MAIN);
    lv_label_set_long_mode(widget->value_label, LV_LABEL_LONG_CLIP);

    widget->needle_length = scale_dimension(230, size);
}

void rpm_gauge_set_value(rpm_gauge_t * widget, int32_t value, const char * text)
{
    if(!widget->initialized || value != widget->last_value) {
        lv_scale_set_line_needle_value(widget->scale, widget->needle, widget->needle_length, value);
        lv_arc_set_value(widget->arc, value);
        widget->last_value = value;
    }
    if(!widget->initialized || strcmp(widget->last_text, text) != 0) {
        lv_label_set_text_static(widget->value_label, text);
        strncpy(widget->last_text, text, sizeof(widget->last_text));
        widget->last_text[sizeof(widget->last_text) - 1] = '\0';
    }
    widget->initialized = true;
}
