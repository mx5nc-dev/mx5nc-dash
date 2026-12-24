#ifndef DASH_CIRCUIT_H
#define DASH_CIRCUIT_H

#include "lvgl/lvgl.h"

void create_dash_circuit(lv_obj_t * screen);
/* Feeds the GPS fixes to the lap engine: call on every UI tick, whichever dash is displayed. */
void poll_dash_circuit(void);
void update_dash_circuit(void);

#endif
