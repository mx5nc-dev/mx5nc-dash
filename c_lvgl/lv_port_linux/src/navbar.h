/**
 * @file lv_dash.h
 *
 */

 #ifndef LV_navbar_H
 #define LV_navbar_H

 #ifdef __cplusplus
 extern "C" {
 #endif

 /*********************
  *      INCLUDES
  *********************/
#include "lvgl/lvgl.h"




 /*********************
  *      DEFINES
  *********************/

 /**********************
  *      TYPEDEFS
  **********************/

 /**********************
  * GLOBAL PROTOTYPES
  **********************/
 void create_navbar(lv_obj_t *screen);
 void move_navbar_to_screen(lv_obj_t *screen);
 void update_navbar(void);

 void set_record(char enabled);
 void navbar_set_last_click(int x, int y);

 extern lv_area_t area_rec;
 extern lv_area_t area_scr;
 extern lv_area_t area_r;
 extern lv_area_t area_l;

 extern lv_obj_t * btn_rec;
 extern lv_obj_t * btn_scr ;
 extern lv_obj_t * btn_r;
 extern lv_obj_t * btn_l;


 extern  lv_obj_t * label_status_l;
 extern lv_obj_t * label_status_r;
 extern lv_obj_t * label_status_dash;
 /**********************
  *      MACROS
  **********************/
LV_FONT_DECLARE(consolas_25)
LV_FONT_DECLARE(consolas_35)
LV_FONT_DECLARE(consolas_50)


 #ifdef __cplusplus
 } /*extern "C"*/
 #endif

 #endif /*LV_dash_H*/
