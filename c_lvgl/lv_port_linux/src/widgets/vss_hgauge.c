#include "vss_hgauge.h"

LV_FONT_DECLARE(consolas_25)

static lv_style_t indicator_style;
static bool style_initialized;

#define VSS_HGAUGE_HEIGHT 45

static void init_style(void)
{
    if(style_initialized) return;

    lv_style_init(&indicator_style);
    lv_style_set_bg_color(&indicator_style, lv_color_make(0, 255, 0));
    lv_style_set_radius(&indicator_style, 0);

    style_initialized = true;
}

void vss_hgauge_create(vss_hgauge_t * widget, lv_obj_t * parent,
                       int x, int y, int width, int height)
{
    static const int tick_speeds[VSS_HGAUGE_TICK_COUNT] = {0, 30, 50,70, 80, 90, 110, 130, 150};
    init_style();

    widget->bar = lv_bar_create(parent);
    lv_bar_set_orientation(widget->bar, LV_BAR_ORIENTATION_HORIZONTAL);
    lv_obj_set_size(widget->bar, width, height);
    lv_obj_set_pos(widget->bar, x, y);
    lv_bar_set_range(widget->bar, 0, 160);
    lv_obj_set_style_bg_color(widget->bar, lv_color_make(30, 35, 40), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(widget->bar, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_border_width(widget->bar, 2, LV_PART_MAIN);
    lv_obj_set_style_border_color(widget->bar, lv_color_make(150, 155, 160), LV_PART_MAIN);
    lv_obj_set_style_radius(widget->bar, 0, LV_PART_MAIN);
    lv_obj_add_style(widget->bar, &indicator_style, LV_PART_INDICATOR);

    for(int index = 0; index < VSS_HGAUGE_TICK_COUNT; index++) {
        int speed = tick_speeds[index];
        int tick_x = x + (speed * width) / 160;

        widget->tick_points[index][0] = (lv_point_precise_t){tick_x, y};
        widget->tick_points[index][1] = (lv_point_precise_t){tick_x, y + height};

        lv_obj_t * tick_mark = lv_line_create(parent);
        lv_line_set_points(tick_mark, widget->tick_points[index], 2);
        lv_obj_set_style_line_color(tick_mark, lv_color_white(), LV_PART_MAIN);
        lv_obj_set_style_line_width(tick_mark, 3, LV_PART_MAIN);

        lv_obj_t * tick_label = lv_label_create(parent);
        lv_label_set_text_fmt(tick_label, "%d", speed);
        lv_obj_set_pos(tick_label, tick_x - 20, y -30);
        lv_obj_set_style_text_font(tick_label, &consolas_25, LV_PART_MAIN);
        lv_obj_set_style_text_color(tick_label, lv_color_make(255, 255, 255), LV_PART_MAIN);
    }
}

void vss_hgauge_set_value(vss_hgauge_t * widget, int32_t value)
{
    if(widget->initialized && widget->last_value == value) return;
    lv_bar_set_value(widget->bar, value, LV_ANIM_OFF);
    widget->last_value = value;
    widget->initialized = true;
}