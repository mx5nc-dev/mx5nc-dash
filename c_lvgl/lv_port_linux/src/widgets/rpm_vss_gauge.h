#ifndef RPM_VSS_GAUGE_H
#define RPM_VSS_GAUGE_H

#include "lvgl/lvgl.h"

typedef struct {
    lv_obj_t * scale;
    lv_obj_t * needle;
    lv_obj_t * arc;
    lv_obj_t * rpm_value_label;
    lv_obj_t * vss_value_label;
    lv_obj_t * gps_value_label;
    int32_t needle_length;
    int32_t needle_edge_radius;
    lv_point_precise_t needle_points[2];
    int32_t last_rpm_value;
    char last_rpm_text[16];
    char last_vss_text[16];
    char last_gps_text[16];
    bool rpm_initialized;
} rpm_vss_gauge_t;

void rpm_vss_gauge_create(rpm_vss_gauge_t * widget, lv_obj_t * parent, int x, int y, int32_t size);
void rpm_vss_gauge_set_values(rpm_vss_gauge_t * widget, int32_t rpm_value,
                              const char * rpm_text, const char * vss_text, const char * gps_text);

#endif
