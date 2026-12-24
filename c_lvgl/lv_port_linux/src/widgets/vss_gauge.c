#include "vss_gauge.h"
#include <string.h>

LV_FONT_DECLARE(consolas_35)
LV_FONT_DECLARE(consolas_50)

static lv_style_t indicator_style;
static lv_style_t minor_ticks_style;
static lv_style_t main_line_style;
static lv_style_t title_style;
static lv_style_t value_style;
static bool styles_initialized;

static void init_styles(void)
{
    if(styles_initialized) return;

    lv_style_init(&indicator_style);
    lv_style_set_text_font(&indicator_style, &consolas_35);
    lv_style_set_text_color(&indicator_style, lv_color_white());
    lv_style_set_line_color(&indicator_style, lv_color_make(200, 200, 200));
    lv_style_set_line_width(&indicator_style, 8);

    lv_style_init(&minor_ticks_style);
    lv_style_set_line_color(&minor_ticks_style, lv_color_make(200, 200, 200));
    lv_style_set_line_width(&minor_ticks_style, 4);

    lv_style_init(&main_line_style);
    lv_style_set_arc_color(&main_line_style, lv_color_make(200, 200, 200));
    lv_style_set_arc_width(&main_line_style, 14);

    lv_style_init(&title_style);
    lv_style_set_text_color(&title_style, lv_color_make(148, 143, 0));

    lv_style_init(&value_style);
    lv_style_set_text_color(&value_style, lv_color_white());
    lv_style_set_border_width(&value_style, 2);
    lv_style_set_border_color(&value_style, lv_color_make(148, 143, 0));

    styles_initialized = true;
}

void vss_gauge_create(vss_gauge_t * widget, lv_obj_t * parent, int x, int y)
{
    static const char * labels[] = {
        "10", "", "30", "", "50", "", "70", "80", "90", "", "110",
        "", "130", "", "150", "", "170", "", "190", "", "210", NULL
    };
    init_styles();

    lv_obj_t * outer_ring = lv_arc_create(parent);
    lv_obj_set_size(outer_ring, 580, 580);
    lv_obj_set_pos(outer_ring, x, y);
    lv_arc_set_rotation(outer_ring, 0);
    lv_arc_set_bg_angles(outer_ring, 0, 360);
    lv_obj_remove_style(outer_ring, NULL, LV_PART_KNOB);
    lv_obj_remove_flag(outer_ring, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_style_arc_color(outer_ring, lv_color_make(150, 150, 150), LV_PART_MAIN);
    lv_arc_set_value(outer_ring, 0);

    lv_obj_t * background = lv_arc_create(parent);
    lv_obj_set_size(background, 528, 528);
    lv_obj_set_pos(background, x + 26, y + 26);
    lv_arc_set_rotation(background, 80);
    lv_arc_set_bg_angles(background, 0, 290);
    lv_obj_remove_style(background, NULL, LV_PART_KNOB);
    lv_obj_remove_flag(background, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_style_arc_width(background, 120, LV_PART_MAIN);
    lv_obj_set_style_arc_color(background, lv_color_make(75, 75, 75), LV_PART_MAIN);
    lv_obj_set_style_arc_rounded(background, false, LV_PART_MAIN);
    lv_arc_set_value(background, 0);

    widget->scale = lv_scale_create(parent);
    lv_obj_set_size(widget->scale, 500, 500);
    lv_obj_set_pos(widget->scale, x + 40, y + 40);
    lv_scale_set_label_show(widget->scale, true);
    lv_scale_set_mode(widget->scale, LV_SCALE_MODE_ROUND_INNER);
    lv_obj_set_style_translate_x(widget->scale, -20, LV_PART_INDICATOR);
    lv_scale_set_angle_range(widget->scale, 270);
    lv_scale_set_rotation(widget->scale, 90);
    lv_scale_set_total_tick_count(widget->scale, 41);
    lv_scale_set_major_tick_every(widget->scale, 2);
    lv_obj_set_style_length(widget->scale, 20, LV_PART_ITEMS);
    lv_obj_set_style_length(widget->scale, 25, LV_PART_INDICATOR);
    lv_scale_set_range(widget->scale, 10, 210);
    lv_scale_set_text_src(widget->scale, labels);
    lv_obj_add_style(widget->scale, &indicator_style, LV_PART_INDICATOR);
    lv_obj_add_style(widget->scale, &minor_ticks_style, LV_PART_ITEMS);
    lv_obj_add_style(widget->scale, &main_line_style, LV_PART_MAIN);

    widget->needle = lv_line_create(widget->scale);
    lv_obj_set_style_line_width(widget->needle, 8, LV_PART_MAIN);
    lv_obj_set_style_line_rounded(widget->needle, true, LV_PART_MAIN);
    lv_obj_set_style_line_color(widget->needle, lv_color_make(255, 0, 0), LV_PART_MAIN);

    widget->arc = lv_arc_create(widget->scale);
    lv_obj_set_size(widget->arc, 500, 500);
    lv_arc_set_range(widget->arc, 10, 210);
    lv_arc_set_rotation(widget->arc, 90);
    lv_arc_set_bg_angles(widget->arc, 0, 270);
    lv_obj_remove_style(widget->arc, NULL, LV_PART_KNOB);
    lv_obj_remove_flag(widget->arc, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_center(widget->arc);
    lv_obj_set_style_arc_color(widget->arc, lv_color_make(200, 200, 200), LV_PART_MAIN);
    lv_obj_set_style_arc_color(widget->arc, lv_color_make(0, 255, 0), LV_PART_INDICATOR);
    lv_obj_move_foreground(widget->needle);

    lv_obj_t * title = lv_label_create(parent);
    lv_label_set_text_static(title, "VSS");
    lv_obj_set_style_text_font(title, &consolas_35, LV_PART_MAIN);
    lv_obj_set_pos(title, x + 348, y + 351);
    lv_obj_set_style_text_align(title, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
    lv_obj_add_style(title, &title_style, LV_PART_MAIN);

    widget->value_label = lv_label_create(parent);
    lv_label_set_text_static(widget->value_label, "-");
    lv_obj_set_style_text_font(widget->value_label, &consolas_50, LV_PART_MAIN);
    lv_obj_set_pos(widget->value_label, x + 348, y + 389);
    lv_obj_set_width(widget->value_label, 160);
    lv_obj_set_style_pad_all(widget->value_label, 5, LV_PART_MAIN);
    lv_obj_set_style_text_align(widget->value_label, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
    lv_obj_add_style(widget->value_label, &value_style, LV_PART_MAIN);
    lv_label_set_long_mode(widget->value_label, LV_LABEL_LONG_CLIP);
}

void vss_gauge_set_value(vss_gauge_t * widget, int32_t value, const char * text)
{
    if(!widget->initialized || value != widget->last_value) {
        lv_scale_set_line_needle_value(widget->scale, widget->needle, 230, value);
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
