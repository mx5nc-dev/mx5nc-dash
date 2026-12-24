#include "measurement_chart.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

LV_FONT_DECLARE(consolas_25)

#define VALUE_SCALE 1000.0
#define VALUE_LIMIT 1000000.0
#define AXIS_GUTTER 90

static lv_obj_t * create_label(lv_obj_t * parent, const char * text, lv_align_t align, int x, int y)
{
    lv_obj_t * label = lv_label_create(parent);
    lv_label_set_text(label, text);
    lv_obj_set_style_text_font(label, &consolas_25, 0);
    lv_obj_set_style_text_color(label, lv_color_make(150, 150, 150), 0);
    lv_obj_align(label, align, x, y);
    return label;
}

static void apply_range(measurement_chart_t * widget, double low, double high, int decimals)
{
    widget->range_min = low;
    widget->range_max = high;
    lv_chart_set_axis_range(widget->chart, LV_CHART_AXIS_PRIMARY_Y, (int32_t)lround(low * VALUE_SCALE), (int32_t)lround(high * VALUE_SCALE));
    char text[24];
    snprintf(text, sizeof(text), "%+.*f", decimals, high);
    lv_label_set_text(widget->max_label, text);
    snprintf(text, sizeof(text), "%+.*f", decimals, low);
    lv_label_set_text(widget->min_label, text);
}

/* 1, 2 or 5 times a power of ten. */
static double nice_step(double raw)
{
    double power = pow(10.0, floor(log10(raw)));
    double fraction = raw / power;
    return power * (fraction <= 1.0 ? 1.0 : fraction <= 2.0 ? 2.0 : fraction <= 5.0 ? 5.0 : 10.0);
}

/* Fit the Y range to the measurements still in the window. */
static void update_range(measurement_chart_t * widget)
{
    const int32_t * values = lv_chart_get_series_y_array(widget->chart, widget->series);
    uint32_t count = lv_chart_get_point_count(widget->chart);
    bool found = false;
    double low = 0.0, high = 0.0;
    for(uint32_t i = 0; i < count; i++) {
        if(values[i] == LV_CHART_POINT_NONE) continue;
        double value = values[i] / VALUE_SCALE;
        if(!found || value < low) low = value;
        if(!found || value > high) high = value;
        found = true;
    }
    if(!found) return;

    if(high - low < widget->min_span) {
        double middle = (low + high) / 2.0;
        low = middle - widget->min_span / 2.0;
        high = middle + widget->min_span / 2.0;
    }
    double step = nice_step((high - low) / 4.0);
    double new_low = floor(low / step) * step;
    double new_high = ceil(high / step) * step;
    if(new_high <= new_low) new_high = new_low + step;
    if(new_low == widget->range_min && new_high == widget->range_max) return;
    int decimals = step >= 1.0 ? 0 : LV_CLAMP(1, (int)ceil(-log10(step)), 3);
    apply_range(widget, new_low, new_high, decimals);
}

void measurement_chart_create(measurement_chart_t * widget, lv_obj_t * parent, const char * title, const char * unit, int x, int y, int width, int height, double initial_minimum, double initial_maximum, double min_span, lv_color_t color)
{
    *widget = (measurement_chart_t){.title = title, .unit = unit, .min_span = min_span};
    widget->container = lv_obj_create(parent);
    lv_obj_set_pos(widget->container, x, y);
    lv_obj_set_size(widget->container, width, height);
    lv_obj_remove_flag(widget->container, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_pad_all(widget->container, 10, 0);
    lv_obj_set_style_radius(widget->container, 10, 0);
    lv_obj_set_style_bg_color(widget->container, lv_color_make(25, 30, 36), 0);
    lv_obj_set_style_border_color(widget->container, lv_color_make(120, 130, 140), 0);
    lv_obj_set_style_border_width(widget->container, 1, 0);

    widget->value_label = create_label(widget->container, "", LV_ALIGN_TOP_LEFT, 0, 0);
    lv_obj_set_style_text_color(widget->value_label, color, 0);
    lv_label_set_text_fmt(widget->value_label, "%s  -- %s", title, unit);

    widget->chart = lv_chart_create(widget->container);
    lv_obj_set_pos(widget->chart, AXIS_GUTTER, 36);
    lv_obj_set_size(widget->chart, width - AXIS_GUTTER - 28, height - 90);
    lv_obj_remove_flag(widget->chart, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_style_pad_all(widget->chart, 0, 0);
    lv_obj_set_style_radius(widget->chart, 0, 0);
    lv_obj_set_style_bg_opa(widget->chart, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(widget->chart, 0, 0);
    lv_obj_set_style_line_color(widget->chart, lv_color_make(50, 50, 50), LV_PART_MAIN);
    lv_obj_set_style_line_width(widget->chart, 2, LV_PART_ITEMS);
    lv_obj_set_style_size(widget->chart, 0, 0, LV_PART_INDICATOR);
    lv_chart_set_type(widget->chart, LV_CHART_TYPE_LINE);
    lv_chart_set_point_count(widget->chart, MEASUREMENT_CHART_POINT_COUNT);
    lv_chart_set_update_mode(widget->chart, LV_CHART_UPDATE_MODE_SHIFT);
    lv_chart_set_div_line_count(widget->chart, 5, 4);
    widget->series = lv_chart_add_series(widget->chart, color, LV_CHART_AXIS_PRIMARY_Y);
    lv_chart_set_all_value(widget->chart, widget->series, LV_CHART_POINT_NONE);

    widget->max_label = create_label(widget->container, "", LV_ALIGN_TOP_LEFT, 0, 30);
    widget->min_label = create_label(widget->container, "", LV_ALIGN_BOTTOM_LEFT, 0, -26);
    apply_range(widget, initial_minimum, initial_maximum, 1);
    create_label(widget->container, "-15 s", LV_ALIGN_BOTTOM_LEFT, AXIS_GUTTER, 0);
    create_label(widget->container, "0 s", LV_ALIGN_BOTTOM_RIGHT, -5, 0);
}

void measurement_chart_update(measurement_chart_t * widget, double value, bool valid, uint32_t now)
{
    valid = valid && isfinite(value);
    char text[80];
    if(valid) snprintf(text, sizeof(text), "%s  %+.2f %s", widget->title, value, widget->unit);
    else snprintf(text, sizeof(text), "%s  -- %s", widget->title, widget->unit);
    if(strcmp(widget->last_text, text) != 0) {
        lv_label_set_text(widget->value_label, text);
        strcpy(widget->last_text, text);
    }

    if(!widget->started) {
        widget->last_sample_tick = now - MEASUREMENT_CHART_SAMPLE_MS;
        widget->started = true;
    }
    uint32_t steps = (now - widget->last_sample_tick) / MEASUREMENT_CHART_SAMPLE_MS;
    if(steps == 0) return;
    widget->last_sample_tick += steps * MEASUREMENT_CHART_SAMPLE_MS;
    /* A delayed UI update is a gap, never a repetition of the latest measurement. */
    if(steps >= MEASUREMENT_CHART_POINT_COUNT) {
        lv_chart_set_all_value(widget->chart, widget->series, LV_CHART_POINT_NONE);
    }
    else {
        for(uint32_t i = 1; i < steps; i++) lv_chart_set_next_value(widget->chart, widget->series, LV_CHART_POINT_NONE);
    }
    lv_chart_set_next_value(widget->chart, widget->series, valid ? (int32_t)lround(LV_CLAMP(-VALUE_LIMIT, value, VALUE_LIMIT) * VALUE_SCALE) : LV_CHART_POINT_NONE);
    update_range(widget);
}