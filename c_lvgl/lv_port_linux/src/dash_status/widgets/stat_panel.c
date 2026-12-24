#include "stat_panel.h"

LV_FONT_DECLARE(consolas_25)
LV_FONT_DECLARE(consolas_35)

lv_obj_t * dash_status_stat_panel_create(lv_obj_t * screen, const char * title, int x, int y, int width, int height)
{
    lv_obj_t * panel = lv_obj_create(screen);
    lv_obj_set_size(panel, width, height);
    lv_obj_set_pos(panel, x, y);
    lv_obj_set_style_bg_color(panel, lv_color_make(17, 24, 30), 0);
    lv_obj_set_style_border_width(panel, 1, 0);
    lv_obj_set_style_border_color(panel, lv_color_make(43, 57, 67), 0);
    lv_obj_set_style_radius(panel, 0, 0);
    lv_obj_set_style_pad_all(panel, 12, 0);
    lv_obj_set_style_pad_row(panel, 4, 0);
    lv_obj_set_flex_flow(panel, LV_FLEX_FLOW_COLUMN);
    lv_obj_remove_flag(panel, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t * label = lv_label_create(panel);
    lv_label_set_text(label, title);
    lv_obj_set_style_text_font(label, &consolas_35, 0);
    lv_obj_set_style_text_color(label, lv_color_make(70, 191, 213), 0);

    return panel;
}

lv_obj_t * dash_status_stat_panel_create_value(lv_obj_t * panel)
{
    lv_obj_t * label = lv_label_create(panel);
    lv_obj_set_width(label, LV_PCT(100));
    lv_obj_set_style_text_font(label, &consolas_25, 0);
    lv_obj_set_style_text_color(label, lv_color_make(241, 245, 247), 0);
    return label;
}
