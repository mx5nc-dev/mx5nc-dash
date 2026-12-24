#include "rpm_vss_gauge.h"
#include <math.h>
#include <string.h>

LV_FONT_DECLARE(consolas_23)
LV_FONT_DECLARE(consolas_35)
LV_FONT_DECLARE(consolas_50)

#define RPM_VSS_GAUGE_BASE_SIZE 580
#define RPM_VSS_GAUGE_ROTATION 135
#define RPM_VSS_GAUGE_ANGLE_RANGE 270
#define RPM_VSS_GAUGE_MAX_RPM 8000
#define RPM_VSS_GAUGE_NEEDLE_LENGTH 110

static lv_style_t indicator_style;
static lv_style_t minor_ticks_style;
static lv_style_t main_line_style;
static lv_style_t value_style;
static lv_style_t unit_style;
static bool styles_initialized;

static int32_t scale_dimension(int32_t value, int32_t size)
{
    int32_t scaled = (value * size + RPM_VSS_GAUGE_BASE_SIZE / 2) / RPM_VSS_GAUGE_BASE_SIZE;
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

    lv_style_init(&value_style);
    lv_style_set_text_color(&value_style, lv_color_white());

    lv_style_init(&unit_style);
    lv_style_set_text_color(&unit_style, lv_color_make(63, 154, 218));

    styles_initialized = true;
}

static lv_obj_t * create_value_row(lv_obj_t * parent, const char * unit, const lv_font_t * value_font,
                                   int32_t x, int32_t y, int32_t width, int32_t size)
{
    int32_t value_width = scale_dimension(165, size);
    int32_t unit_offset_y = value_font == &consolas_50 ? 22 : 10;

    lv_obj_t * value_label = lv_label_create(parent);
    lv_label_set_text_static(value_label, "-");
    lv_obj_set_style_text_font(value_label, value_font, LV_PART_MAIN);
    lv_obj_set_pos(value_label, x, y);
    lv_obj_set_width(value_label, value_width);
    lv_obj_set_style_text_align(value_label, LV_TEXT_ALIGN_RIGHT, LV_PART_MAIN);
    lv_obj_add_style(value_label, &value_style, LV_PART_MAIN);
    lv_label_set_long_mode(value_label, LV_LABEL_LONG_CLIP);

    lv_obj_t * unit_label = lv_label_create(parent);
    lv_label_set_text_static(unit_label, unit);
    lv_obj_set_style_text_font(unit_label, &consolas_23, LV_PART_MAIN);
    lv_obj_set_pos(unit_label, x + value_width + scale_dimension(8, size), y + unit_offset_y);
    lv_obj_set_width(unit_label, width - value_width - scale_dimension(8, size));
    lv_obj_set_style_text_align(unit_label, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN);
    lv_obj_add_style(unit_label, &unit_style, LV_PART_MAIN);

    return value_label;
}

void rpm_vss_gauge_create(rpm_vss_gauge_t * widget, lv_obj_t * parent, int x, int y, int32_t size)
{
    static const char * labels[] = {"0", "1", "2", "3", "4", "5", "6", "7", "8", NULL};
    const lv_font_t * scale_font = size < 500 ? &consolas_35 : &consolas_50;
    const lv_font_t * value_font = &consolas_50;
    int32_t background_size = scale_dimension(528, size);
    int32_t scale_size = scale_dimension(500, size);
    int32_t red_zone_size = scale_dimension(514, size);
    int32_t gauge_offset = (size - scale_size) / 2;
    int32_t text_width = scale_dimension(260, size);
    int32_t centered_x = x + (size - text_width) / 2;
    int32_t rpm_text_y = y + scale_dimension(465, size);
    int32_t gps_text_y = rpm_text_y - lv_font_get_line_height(value_font) - 5;
    int32_t vss_text_y = gps_text_y - lv_font_get_line_height(value_font) - 5;
    init_styles();

    lv_obj_t * background = lv_arc_create(parent);
    lv_obj_set_size(background, background_size, background_size);
    lv_obj_set_pos(background, x + (size - background_size) / 2, y + (size - background_size) / 2);
    lv_arc_set_rotation(background, RPM_VSS_GAUGE_ROTATION - 10);
    lv_arc_set_bg_angles(background, 0, 290);
    lv_obj_remove_style(background, NULL, LV_PART_KNOB);
    lv_obj_remove_flag(background, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_style_arc_width(background, scale_dimension(100, size), LV_PART_MAIN);
    lv_obj_set_style_arc_color(background, lv_color_make(148, 143, 0), LV_PART_MAIN);
    lv_obj_set_style_arc_rounded(background, false, LV_PART_MAIN);
    lv_arc_set_value(background, 0);

    widget->scale = lv_scale_create(parent);
    lv_obj_set_size(widget->scale, scale_size, scale_size);
    lv_obj_set_pos(widget->scale, x + gauge_offset, y + gauge_offset);
    lv_obj_add_flag(widget->scale, LV_OBJ_FLAG_OVERFLOW_VISIBLE);
    lv_scale_set_label_show(widget->scale, true);
    lv_scale_set_mode(widget->scale, LV_SCALE_MODE_ROUND_INNER);
    lv_obj_set_style_translate_x(widget->scale, -scale_dimension(16, size), LV_PART_INDICATOR);
    lv_scale_set_angle_range(widget->scale, 270);
    lv_scale_set_rotation(widget->scale, RPM_VSS_GAUGE_ROTATION);
    lv_scale_set_total_tick_count(widget->scale, 25);
    lv_scale_set_major_tick_every(widget->scale, 3);
    lv_obj_set_style_length(widget->scale, scale_dimension(28, size), LV_PART_ITEMS);
    lv_obj_set_style_length(widget->scale, scale_dimension(33, size), LV_PART_INDICATOR);
    lv_scale_set_range(widget->scale, 0, 8000);
    lv_scale_set_text_src(widget->scale, labels);
    lv_obj_add_style(widget->scale, &indicator_style, LV_PART_INDICATOR);
    lv_obj_add_style(widget->scale, &minor_ticks_style, LV_PART_ITEMS);
    lv_obj_add_style(widget->scale, &main_line_style, LV_PART_MAIN);
    lv_obj_set_style_text_font(widget->scale, scale_font, LV_PART_INDICATOR);
    lv_obj_set_style_line_width(widget->scale, scale_dimension(8, size), LV_PART_INDICATOR);
    lv_obj_set_style_line_width(widget->scale, scale_dimension(4, size), LV_PART_ITEMS);
    lv_obj_set_style_arc_width(widget->scale, scale_dimension(22, size), LV_PART_MAIN);

    widget->needle = lv_line_create(widget->scale);
    lv_obj_set_style_line_width(widget->needle, scale_dimension(8, size), LV_PART_MAIN);
    lv_obj_set_style_line_rounded(widget->needle, true, LV_PART_MAIN);
    lv_obj_set_style_line_color(widget->needle, lv_color_make(255, 0, 0), LV_PART_MAIN);

    lv_obj_t * red_zone = lv_arc_create(widget->scale);
    lv_obj_set_size(red_zone, red_zone_size, red_zone_size);
    lv_obj_center(red_zone);
    lv_arc_set_rotation(red_zone, RPM_VSS_GAUGE_ROTATION + 210);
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
    lv_arc_set_rotation(widget->arc, RPM_VSS_GAUGE_ROTATION);
    lv_arc_set_bg_angles(widget->arc, 0, 270);
    lv_obj_remove_style(widget->arc, NULL, LV_PART_KNOB);
    lv_obj_remove_flag(widget->arc, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_center(widget->arc);
    lv_obj_set_style_arc_color(widget->arc, lv_color_black(), LV_PART_MAIN);
    lv_obj_set_style_arc_width(widget->arc, scale_dimension(18, size), LV_PART_MAIN);
    lv_obj_set_style_arc_rounded(widget->arc, false, LV_PART_MAIN);
    lv_obj_set_style_arc_color(widget->arc, lv_color_make(0, 255, 0), LV_PART_INDICATOR);
    lv_obj_set_style_arc_width(widget->arc, scale_dimension(18, size), LV_PART_INDICATOR);
    lv_obj_set_style_arc_rounded(widget->arc, false, LV_PART_INDICATOR);
    lv_obj_move_foreground(widget->needle);

    widget->vss_value_label = create_value_row(parent, "km/h", value_font, centered_x,
                                                vss_text_y, text_width, size);
    widget->gps_value_label = create_value_row(parent, "GPS", value_font, centered_x,
                                                gps_text_y, text_width, size);
    widget->rpm_value_label = create_value_row(parent, "RPM", value_font, centered_x,
                                                rpm_text_y, text_width, size);

    widget->needle_length = RPM_VSS_GAUGE_NEEDLE_LENGTH;
    widget->needle_edge_radius = scale_size / 2;
    lv_line_set_points_mutable(widget->needle, widget->needle_points, 2);
}

/* The needle runs from the gauge edge towards the center, not from the center. */
static void update_needle(rpm_vss_gauge_t * widget, int32_t rpm_value)
{
    int32_t clamped = LV_CLAMP(0, rpm_value, RPM_VSS_GAUGE_MAX_RPM);
    double angle = (RPM_VSS_GAUGE_ROTATION + (double)RPM_VSS_GAUGE_ANGLE_RANGE * clamped / RPM_VSS_GAUGE_MAX_RPM) * M_PI / 180.0;
    double center = widget->needle_edge_radius;
    double inner = widget->needle_edge_radius - widget->needle_length;
    widget->needle_points[0].x = center + widget->needle_edge_radius * cos(angle);
    widget->needle_points[0].y = center + widget->needle_edge_radius * sin(angle);
    widget->needle_points[1].x = center + inner * cos(angle);
    widget->needle_points[1].y = center + inner * sin(angle);
    lv_obj_align(widget->needle, LV_ALIGN_TOP_LEFT, 0, 0);
    lv_obj_invalidate(widget->needle);
}

void rpm_vss_gauge_set_values(rpm_vss_gauge_t * widget, int32_t rpm_value,
                              const char * rpm_text, const char * vss_text, const char * gps_text)
{
    if(!widget->rpm_initialized || rpm_value != widget->last_rpm_value) {
        update_needle(widget, rpm_value);
        lv_arc_set_value(widget->arc, rpm_value);
        widget->last_rpm_value = rpm_value;
    }
    if(!widget->rpm_initialized || strcmp(widget->last_rpm_text, rpm_text) != 0) {
        lv_label_set_text(widget->rpm_value_label, rpm_text);
        strncpy(widget->last_rpm_text, rpm_text, sizeof(widget->last_rpm_text));
        widget->last_rpm_text[sizeof(widget->last_rpm_text) - 1] = '\0';
    }
    if(!widget->rpm_initialized || strcmp(widget->last_vss_text, vss_text) != 0) {
        lv_label_set_text(widget->vss_value_label, vss_text);
        strncpy(widget->last_vss_text, vss_text, sizeof(widget->last_vss_text));
        widget->last_vss_text[sizeof(widget->last_vss_text) - 1] = '\0';
    }
    if(!widget->rpm_initialized || strcmp(widget->last_gps_text, gps_text) != 0) {
        lv_label_set_text(widget->gps_value_label, gps_text);
        strncpy(widget->last_gps_text, gps_text, sizeof(widget->last_gps_text));
        widget->last_gps_text[sizeof(widget->last_gps_text) - 1] = '\0';
    }
    widget->rpm_initialized = true;
}
