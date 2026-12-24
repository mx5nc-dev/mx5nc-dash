#ifndef MEASUREMENT_CHART_H
#define MEASUREMENT_CHART_H

#include "lvgl/lvgl.h"

#define MEASUREMENT_CHART_WINDOW_MS 15000U
#define MEASUREMENT_CHART_SAMPLE_MS 100U
#define MEASUREMENT_CHART_POINT_COUNT (MEASUREMENT_CHART_WINDOW_MS / MEASUREMENT_CHART_SAMPLE_MS + 1U)

/* One instance per measurement; call from the UI thread even while hidden. */
typedef struct {
    lv_obj_t * container;
    lv_obj_t * chart;
    lv_obj_t * value_label;
    lv_chart_series_t * series;
    const char * title;
    const char * unit;
    double min_span;   /* smallest displayed range, so that noise is not magnified */
    double range_min;  /* current Y range, adapted to the measurements of the window */
    double range_max;
    lv_obj_t * max_label;
    lv_obj_t * min_label;
    uint32_t last_sample_tick;
    bool started;
    char last_text[80];
} measurement_chart_t;

void measurement_chart_create(measurement_chart_t * widget, lv_obj_t * parent, const char * title, const char * unit, int x, int y, int width, int height, double initial_minimum, double initial_maximum, double min_span, lv_color_t color);
void measurement_chart_update(measurement_chart_t * widget, double value, bool valid, uint32_t now);

#endif