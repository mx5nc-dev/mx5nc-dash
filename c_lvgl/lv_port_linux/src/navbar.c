#include "navbar.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "thread_gps.h"

#include "vars.h"

static lv_style_t style_def;


static lv_obj_t *img_l;
static lv_obj_t *img_r;

static lv_style_t style_button_rec;
static lv_style_t style_button_screenshot;

static  lv_style_t style_label_status;

static  lv_obj_t * label_rec;


static lv_obj_t * label_scr;

 lv_obj_t * btn_rec;
 lv_obj_t * btn_scr ;
 lv_obj_t * btn_r;
 lv_obj_t * btn_l;

 lv_obj_t * label_status_l;
 lv_obj_t * label_status_r;
 lv_obj_t * label_status_dash;


lv_area_t area_rec;
lv_area_t area_scr;
lv_area_t area_r;
lv_area_t area_l;

int rec_enabled=0;
static int last_click_x;
static int last_click_y;

#define NAV_Y_ORIGIN 5
#define NAV_HEIGHT 75

void navbar_set_last_click(int x, int y)
{
    last_click_x = x;
    last_click_y = y;
}

static void create_button_rec(lv_obj_t *screen)
{



    btn_rec = lv_button_create(screen);
    lv_obj_align(btn_rec, LV_ALIGN_TOP_LEFT, 260, NAV_Y_ORIGIN);
    lv_obj_add_flag(btn_rec, LV_OBJ_FLAG_EVENT_BUBBLE);
    lv_obj_remove_flag(btn_rec, LV_OBJ_FLAG_PRESS_LOCK);
    lv_obj_set_height(btn_rec,NAV_HEIGHT);
    lv_obj_set_width(btn_rec,150);


    label_rec = lv_label_create(btn_rec);
    lv_label_set_long_mode(label_rec, LV_LABEL_LONG_MODE_WRAP);
    lv_label_set_text(label_rec, "REC\nPIDS");
    lv_obj_center(label_rec);
    lv_obj_set_style_text_font(label_rec, &consolas_35, 0);
    lv_obj_set_style_text_align(label_rec, LV_TEXT_ALIGN_CENTER, 0);


    lv_obj_add_style(btn_rec, &style_button_rec, 0);

    // Event handlers
    //lv_obj_add_event_cb(btn1, event_handler, LV_EVENT_ALL, NULL);
}



static void create_button_screenshot(lv_obj_t *screen)
{



    btn_scr = lv_button_create(screen);
    lv_obj_add_flag(btn_scr, LV_OBJ_FLAG_EVENT_BUBBLE);
    lv_obj_align(btn_scr, LV_ALIGN_TOP_LEFT, 260+10+150, NAV_Y_ORIGIN);
    lv_obj_remove_flag(btn_scr, LV_OBJ_FLAG_PRESS_LOCK);
    lv_obj_set_height(btn_scr,NAV_HEIGHT);
    lv_obj_set_width(btn_scr,150);


    label_scr = lv_label_create(btn_scr);
    lv_label_set_long_mode(label_scr, LV_LABEL_LONG_MODE_WRAP);
    lv_label_set_text(label_scr, "SAVE\nSCREEN");
    lv_obj_center(label_scr);
    lv_obj_set_style_text_font(label_scr, &consolas_35, 0);
    lv_obj_set_style_text_align(label_scr, LV_TEXT_ALIGN_CENTER, 0);


    lv_obj_add_style(btn_scr, &style_button_screenshot, 0);


    // Event handlers
    //lv_obj_add_event_cb(btn1, event_handler, LV_EVENT_ALL, NULL);
}


static void create_button_left(lv_obj_t *screen)
{
    LV_IMG_DECLARE(left_t);
    btn_l = lv_button_create(screen);
    lv_obj_add_flag(btn_l, LV_OBJ_FLAG_EVENT_BUBBLE);
    img_l = lv_img_create(btn_l);
    lv_img_set_src(img_l, &left_t);
    //lv_obj_set_flag(img1,LV_OBJ_FLAG_HIDDEN,1);

    lv_obj_set_style_image_recolor(img_l,lv_color_make(0,100,200),0);
    lv_obj_set_style_image_recolor_opa(img_l, 255, 0);



    lv_obj_add_style(btn_l, &style_def, 0);

    lv_obj_align(btn_l, LV_ALIGN_TOP_LEFT, 260+10+150+10+150, NAV_Y_ORIGIN);
    lv_obj_align(img_l, LV_ALIGN_CENTER, 0, 0);
    lv_obj_remove_flag(btn_l, LV_OBJ_FLAG_PRESS_LOCK);
    lv_obj_set_height(btn_l,NAV_HEIGHT);
    lv_obj_set_width(btn_l,150);


    //lv_obj_set_style_image_recolor(left,lv_color_make(150,0,0),0);
}

static void create_button_right(lv_obj_t *screen)
{
    LV_IMG_DECLARE(right_t);
    btn_r = lv_button_create(screen);
    lv_obj_add_flag(btn_r, LV_OBJ_FLAG_EVENT_BUBBLE);
    img_r = lv_img_create(btn_r);
    lv_img_set_src(img_r, &right_t);
    //lv_obj_set_flag(img1,LV_OBJ_FLAG_HIDDEN,1);

    lv_obj_set_style_image_recolor(img_r,lv_color_make(0,100,200),0);
    lv_obj_set_style_image_recolor_opa(img_r, 255, 0);

    lv_obj_add_style(btn_r, &style_def, 0);

    lv_obj_align(btn_r, LV_ALIGN_TOP_LEFT, 260+10+150+10+150+10+150, NAV_Y_ORIGIN);
    lv_obj_align(img_r, LV_ALIGN_CENTER, 0, 0);
    lv_obj_remove_flag(btn_r, LV_OBJ_FLAG_PRESS_LOCK);
    lv_obj_set_height(btn_r,NAV_HEIGHT);
    lv_obj_set_width(btn_r,150);

}

void create_status_label(lv_obj_t *screen)
{

    label_status_l = lv_label_create(screen);
    lv_label_set_long_mode(label_status_l, LV_LABEL_LONG_MODE_WRAP);
    lv_obj_set_width(label_status_l,230);
    lv_obj_set_height(label_status_l,NAV_HEIGHT);

    lv_obj_add_style(label_status_l,&style_label_status,0);
    lv_obj_align(label_status_l, LV_ALIGN_TOP_LEFT, 10, 0);

    lv_label_set_text(label_status_l, "GPS\nstatus");



    lv_obj_set_style_text_font(label_status_l, &lv_font_montserrat_18, 0);


    label_status_r = lv_label_create(screen);
    lv_label_set_long_mode(label_status_r, LV_LABEL_LONG_MODE_WRAP);
    lv_obj_set_width(label_status_r,230);
    lv_obj_set_height(label_status_r,NAV_HEIGHT);

    lv_obj_add_style(label_status_r,&style_label_status,0);
    lv_obj_align(label_status_r, LV_ALIGN_TOP_LEFT, 920, 0);

    lv_label_set_text(label_status_r, "PI\nstatus");

    lv_obj_set_style_text_font(label_status_r, &lv_font_montserrat_16, 0);

}

static void create_label_status_dash(lv_obj_t *screen)
{
    label_status_dash = lv_label_create(screen);
    lv_obj_set_pos(label_status_dash, 1158, 32);
    lv_obj_set_style_text_font(label_status_dash, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(label_status_dash, lv_color_white(), 0);
}


void create_navbar(lv_obj_t *screen)
{

    lv_style_init(&style_label_status);
    lv_style_set_text_color(&style_label_status, lv_color_white());
    lv_style_set_outline_width(&style_label_status, 3);
    lv_style_set_outline_color(&style_label_status, lv_color_white());
    lv_style_set_outline_pad(&style_label_status, 0);
    lv_style_set_bg_color(&style_label_status, lv_color_make(0,0,0));
    lv_style_set_pad_all(&style_label_status,10);

    lv_style_init(&style_def);
    lv_style_set_text_color(&style_def, lv_color_white());
    lv_style_set_outline_width(&style_def, 3);
    lv_style_set_outline_color(&style_def, lv_color_white());
    lv_style_set_outline_pad(&style_def, 0);
    lv_style_set_bg_color(&style_def, lv_color_make(0,0,0));

    //Style

    lv_style_init(&style_button_rec);
    lv_style_init(&style_button_screenshot);

    lv_style_set_radius(&style_button_rec, 3);

    lv_style_set_bg_opa(&style_button_rec, LV_OPA_100);



    lv_style_set_border_opa(&style_button_rec, LV_OPA_100);
    lv_style_set_border_width(&style_button_rec, 1);
    lv_style_set_border_color(&style_button_rec, lv_palette_main(LV_PALETTE_GREY));

    lv_style_set_text_color(&style_button_rec, lv_color_white());
    lv_style_set_pad_all(&style_button_rec, 10);


    lv_style_set_outline_width(&style_button_rec, 3);
    lv_style_set_outline_color(&style_button_rec, lv_color_white());
    lv_style_set_outline_pad(&style_button_rec, 0);

    lv_style_copy(&style_button_screenshot, &style_button_rec);

    lv_style_set_bg_color(&style_button_rec, lv_color_make(227,130,27));
    lv_style_set_bg_color(&style_button_screenshot, lv_color_make(0,100,200));

    create_button_rec(screen);
    create_button_screenshot(screen);
    create_button_left(screen);
    create_button_right(screen);





    create_status_label(screen);

    create_label_status_dash(screen);








}

void move_navbar_to_screen(lv_obj_t *screen)
{
lv_obj_set_parent(btn_l, screen);
lv_obj_set_parent(btn_r, screen);
lv_obj_set_parent(btn_rec, screen);
lv_obj_set_parent(btn_scr, screen);
lv_obj_set_parent(label_status_l, screen);
lv_obj_set_parent(label_status_r, screen);
lv_obj_set_parent(label_status_dash, screen);



}

void update_navbar()
{
    //lv_log("%s\n",__FUNCTION__);
    static uint32_t last_update;
    uint32_t now_tick = lv_tick_get();
    if(last_update != 0 && now_tick - last_update < 250) return;
    last_update = now_tick;

    int mhz,temp;
    char strdate[256];
    char buff[100];
    char filename[256];
    FILE *fp;

    time_t now;
    struct tm *tm_info;
    struct timespec t;

    memset(buff,100,0);
    sprintf(filename,"/sys/devices/system/cpu/cpu0/cpufreq/scaling_cur_freq");
    fp = fopen(filename, "r");

    if (fp == NULL)
    {
        //printf("Error: could not open file %s", filename);
        mhz=0;
    }
    else
    {

        fgets(buff, 100, fp);
        fclose(fp);
        mhz=atoi(buff)/1000;

    }


    memset(buff,100,0);
    sprintf(filename,"/sys/class/hwmon/hwmon0/temp1_input");
    fp = fopen(filename, "r");

    if (fp == NULL)
        {
            temp=0;
        }
        else
        {
        fgets(buff, 100, fp);
        fclose(fp);
        temp=atoi(buff)/1000;
        }



    const char * dash_name = lv_obj_get_user_data(lv_obj_get_parent(label_status_dash));
    lv_label_set_text_fmt(label_status_dash,"\n%s\n%d,%d", dash_name ? dash_name : "",last_click_x,last_click_y);

    lv_label_set_text_fmt(label_status_r,"%d MHz | %d °C\nTX %u PIDS/s (E%u)\nRX %u PIDS/s",mhz,temp,stats.nb_pids_tx_per_sec,stats.nb_pids_tx_error_per_sec,stats.nb_pids_rx_per_sec);

    if(gpsavailable)
        lv_label_set_text_fmt(label_status_l,"GPS\n%s", strgpstime);
    else
    {
        memset(strdate,0,256);

        time(&now);
        tm_info=localtime(&now);
        strftime(strdate,sizeof(strdate),"%Y-%m-%d\n%H:%M:%S",tm_info);

        lv_label_set_text_fmt(label_status_l,"GPS not available\n%s", strdate);
    }


if(rec_enabled)
{
        lv_obj_set_style_text_font(label_rec, &consolas_25, 0);
        if(write_usb_enable==1)
            lv_label_set_text(label_rec, "recording\non USB...");
        else
            lv_label_set_text(label_rec, "recording\non SD...");
}
else
{
            lv_obj_set_style_text_font(label_rec, &consolas_35, 0);
        lv_label_set_text(label_rec, "REC\nPIDS");
}

}


void set_record(char enabled)
{

    if(enabled)
    {
        rec_enabled=1;
        //lv_obj_set_style_text_font(label_rec, &consolas_25, 0);
        //lv_label_set_text(label_rec, "rec...");
        lv_style_set_bg_color(&style_button_rec, lv_color_make(227,0,0));


    }
    else
    {
        rec_enabled=0;
        //lv_obj_set_style_text_font(label_rec, &consolas_35, 0);
        //lv_label_set_text(label_rec, "REC\nPIDS");
        lv_style_set_bg_color(&style_button_rec, lv_color_make(227,130,27));

    }
}