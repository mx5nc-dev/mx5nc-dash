
/**
 * @file main
 *
 */

/*********************
 *      INCLUDES
 *********************/
#define _DEFAULT_SOURCE /* needed for usleep() */
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include "lvgl/lvgl.h"
//#include "lvgl/examples/lv_examples.h"
//#include "lvgl/demos/lv_demos.h"

#include "dash_input/dash_input.h"
#include "dash_imu/dash_imu.h"
#include "dash_dtc/dash_dtc.h"
#include "dash_race/dash_race.h"
#include "dash_ram/dash_ram.h"
#include "dash_status/dash_status.h"
#include "dash_main/dash_main.h"
#include "dash_tripmaster/dash_tripmaster.h"
#include "dash_circuit/dash_circuit.h"
#include "navbar.h"
#include "vars.h"
#include "thread_simulation.h"
#include "thread_can.h"
#include "thread_record.h"
#include "thread_gps.h"
#include "thread_serial.h"
#include "thread_imu.h"
#include "thread_usb.h"
#include "thread_affinity.h"
#include "screenshot.h"

#include "lvgl/src/drivers/lv_drivers.h"

/*********************
 *      DEFINES
 *********************/

/**********************
 *      TYPEDEFS
 **********************/

/**********************
 *  STATIC PROTOTYPES
 **********************/
static lv_display_t * hal_init(int32_t w, int32_t h);
static void update_ui(lv_timer_t * timer);
static void pointer_clicked_cb(lv_event_t * e);
#if !APP_USE_SDL
static void input_device_discovered(lv_indev_t * indev, lv_evdev_type_t type, void * user_data);
#endif

/**********************
 *  STATIC VARIABLES
 **********************/

/**********************
 *      MACROS
 **********************/

/**********************
 *   GLOBAL FUNCTIONS
 **********************/



/*********************
 *      DEFINES
 *********************/
#define NB_SCREENS 9
#define SCREEN_MAIN_IDX 6


/**********************
 *      TYPEDEFS
 **********************/

/**********************
 *      VARIABLES
 **********************/
lv_obj_t * screens[NB_SCREENS];
lv_obj_t * current_screen;
int current_screen_idx=SCREEN_MAIN_IDX;

/**********************
 *  STATIC PROTOTYPES
 **********************/

static void my_event_cb(lv_event_t * e)
{
  lv_obj_t * target = lv_event_get_target_obj(e);

  if(target == btn_r)
  {
    if(current_screen_idx==NB_SCREENS-1)
        {
          current_screen_idx=0;
        }
        else if(current_screen_idx<NB_SCREENS-1)
        {
          current_screen_idx=current_screen_idx+1;
        }

        current_screen=screens[current_screen_idx];
        move_navbar_to_screen(current_screen);
        lv_screen_load(current_screen);
          return;
  }

        if(target == btn_l)
  {
    if(current_screen_idx==0)
        {
          current_screen_idx=NB_SCREENS-1;
        }
        else if(current_screen_idx>0)
        {
          current_screen_idx=current_screen_idx-1;
        }

        current_screen=screens[current_screen_idx];
        move_navbar_to_screen(current_screen);
        lv_screen_load(current_screen);
        return;
  }

  if(target == btn_rec)
  {
    if(record_enabled==0)
      record_enabled=1;
    else
      record_enabled=0;
    return;
  }

  if(target == btn_scr)
  {
    screenshot_create(lv_scr_act());
  }
}

/**********************
 *   GLOBAL FUNCTIONS
 **********************/
int main(int argc, char **argv)
{
  int i=0;
  const char * invalid_option = NULL;

  for(int argument = 1; argument < argc; argument++) {
    if(strcmp(argv[argument], "--debug") == 0) acquisition_debug_enable();
    else invalid_option = argv[argument];
  }

  if(!acquisition_debug_is_enabled()) {
    (void)freopen("/dev/null", "w", stdout);
    (void)freopen("/dev/null", "w", stderr);
  }

  if(invalid_option != NULL) {
    fprintf(stderr, "Unknown option: %s\nUsage: %s [--debug]\n", invalid_option, argv[0]);
    return EXIT_FAILURE;
  }

  set_current_thread_affinity(0);

  vars_init();

  /*Initialize LVGL*/
  lv_init();

  lv_display_t * display;
#if APP_USE_SDL
  int32_t window_width = atoi(getenv("LV_SIM_WINDOW_WIDTH") ? : "1280");
  int32_t window_height = atoi(getenv("LV_SIM_WINDOW_HEIGHT") ? : "800");
  display = lv_sdl_window_create(window_width, window_height);
#else
  display = lv_linux_fbdev_create();
#endif
  if(display == NULL) return EXIT_FAILURE;

#if !APP_USE_SDL
  lv_linux_fbdev_set_file(display, "/dev/fb0");
#endif

  lv_group_set_default(lv_group_create());
#if APP_USE_SDL
  lv_indev_t * mouse = lv_sdl_mouse_create();
  lv_indev_set_group(mouse, lv_group_get_default());
  lv_indev_set_display(mouse, display);
  lv_indev_add_event_cb(mouse, pointer_clicked_cb, LV_EVENT_CLICKED, mouse);

  lv_indev_t * keyboard = lv_sdl_keyboard_create();
  lv_indev_set_display(keyboard, display);
  lv_indev_set_group(keyboard, lv_group_get_default());
#else
  lv_evdev_discovery_start(input_device_discovered, display);
#endif

  /*Initialize the HAL (display, input devices, tick) for LVGL*/
  //hal_init(1280, 800);



  start_thread_simulation();
  start_thread_can();
  start_thread_record();
  start_thread_gps();
  start_thread_serial();
  start_thread_imu();
  start_thread_usb();

  for(i=0;i<NB_SCREENS;i++)
  {
    screens[i] = lv_obj_create(NULL);
    lv_obj_add_flag( screens[i], LV_OBJ_FLAG_EVENT_BUBBLE);
    lv_group_add_obj(lv_group_get_default(),  screens[i]);
//    lv_obj_add_event_cb(screens[i], my_event_cb, LV_EVENT_KEY  ,NULL);
  //  lv_obj_add_event_cb(screens[i], my_event_cb, LV_EVENT_RELEASED ,NULL);
    lv_obj_add_event_cb(screens[i], my_event_cb, LV_EVENT_CLICKED ,NULL);

  }


  create_dash_input(screens[0]);
  create_dash_dtc(screens[1]);
  create_dash_race(screens[2]);
  create_dash_ram(screens[4]);
  create_dash_status(screens[3]);
  create_dash_imu(screens[5]);
  create_dash_main(screens[6]);
  create_dash_tripmaster(screens[7]);
  create_dash_circuit(screens[8]);



  current_screen=screens[current_screen_idx];
  create_navbar(current_screen);
  lv_screen_load(current_screen);




  lv_timer_t * timer = lv_timer_create(update_ui, LV_DEF_REFR_PERIOD, NULL);



  while(true) {
    lv_timer_handler();
    usleep(5000);
  }


  return 0;
}

static void update_ui(lv_timer_t * timer)
{
  LV_UNUSED(timer);
  update_navbar();
  /* Keep the last 15 seconds of IMU history even when another dash is visible. */
  update_dash_imu();
  poll_dash_tripmaster();
  poll_dash_circuit();

  switch(current_screen_idx) {
    case 0:
      update_dash_input();
      break;
    case 1:
      update_dash_dtc();
      break;
    case 2:
      update_dash_race();
      break;
    case 3:
      update_dash_status();
      break;
    case 4:
      update_dash_ram();
      break;
    case 6:
      update_dash_main();
      break;
    case 7:
      update_dash_tripmaster();
      break;
    case 8:
      update_dash_circuit();
      break;
  }
}

static void pointer_clicked_cb(lv_event_t * e)
{
  lv_indev_t * indev = lv_event_get_user_data(e);
  lv_point_t point;
  lv_indev_get_point(indev, &point);
  printf("Click: %d,%d\n", point.x, point.y);
  navbar_set_last_click(point.x, point.y);
}

#if !APP_USE_SDL
static void input_device_discovered(lv_indev_t * indev, lv_evdev_type_t type, void * user_data)
{
  lv_indev_set_display(indev, user_data);
  lv_indev_set_group(indev, lv_group_get_default());
  if(type == LV_EVDEV_TYPE_REL || type == LV_EVDEV_TYPE_ABS) lv_indev_add_event_cb(indev, pointer_clicked_cb, LV_EVENT_CLICKED, indev);
}
#endif

/**********************
 *   STATIC FUNCTIONS
 **********************/

/**
 * Initialize the Hardware Abstraction Layer (HAL) for the LVGL graphics
 * library

static lv_display_t * hal_init(int32_t w, int32_t h)
{

  lv_group_set_default(lv_group_create());

  lv_display_t * disp = lv_sdl_window_create(w, h);

  lv_display_set_default(disp);



  lv_indev_t * mouse = lv_sdl_mouse_create();
  lv_indev_set_group(mouse, lv_group_get_default());
  lv_indev_set_display(mouse, disp);


  lv_indev_t * kb = lv_sdl_keyboard_create();
  lv_indev_set_display(kb, disp);
  lv_indev_set_group(kb, lv_group_get_default());







  return disp;
}

*/