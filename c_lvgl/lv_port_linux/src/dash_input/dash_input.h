/**
 * @file lv_dash.h
 *
 */

 #ifndef LV_dash_input_H
 #define LV_dash_input_H
 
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
 void create_dash_input(lv_obj_t *screen);
 void update_dash_input(void);
 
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
 