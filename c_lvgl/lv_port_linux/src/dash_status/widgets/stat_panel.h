#ifndef DASH_STATUS_STAT_PANEL_H
#define DASH_STATUS_STAT_PANEL_H

#include "lvgl/lvgl.h"

lv_obj_t * dash_status_stat_panel_create(lv_obj_t * screen, const char * title, int x, int y, int width, int height);
lv_obj_t * dash_status_stat_panel_create_value(lv_obj_t * panel);

#endif
