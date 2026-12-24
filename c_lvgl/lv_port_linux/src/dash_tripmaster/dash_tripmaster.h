#ifndef DASH_TRIPMASTER_H
#define DASH_TRIPMASTER_H

#include "lvgl/lvgl.h"

void create_dash_tripmaster(lv_obj_t * screen);
/* Accumulates the trips from ODO/VSS: call on every UI tick, whichever dash is displayed. */
void poll_dash_tripmaster(void);
void update_dash_tripmaster(void);

#endif
