#include <stdlib.h>

#include "dash_input.h"
#include "vars.h"
#include "widgets/metric_box.h"

LV_FONT_DECLARE(consolas_15)
LV_FONT_DECLARE(consolas_20)
LV_FONT_DECLARE(consolas_23)
LV_FONT_DECLARE(consolas_30)
LV_FONT_DECLARE(consolas_40)
LV_FONT_DECLARE(consolas_45)


static lv_obj_t *dash_screen=NULL;

typedef struct
{
    lv_obj_t *obj;
    lv_obj_t *led;
    lv_obj_t *label;
    int id;
}_led;

#define NB_X 6
#define NB_Y 4

static _led *leds[NB_X][NB_Y];
static metric_box_t sccs_voltage_metric;
static metric_box_t cruise_control_metric;

static lv_style_t txt_style;

static void init_styles()
{

    lv_style_init(&txt_style);
    lv_style_set_text_color(&txt_style, lv_color_make(255,255,255) );



}

static _led * create_led(lv_obj_t *screen, int x, int y,int id)
{

    _led *l=(_led*)malloc(sizeof(_led));

    _vars *v=get_var(id);


    lv_obj_t *obj=lv_obj_create(screen);
    lv_obj_set_width(obj,120);
    lv_obj_set_height(obj,110);
    lv_obj_set_x(obj,x);
    lv_obj_set_y(obj,y);
    lv_obj_set_style_border_width(obj,1,LV_PART_MAIN);
    lv_obj_set_style_radius(obj,0,LV_PART_MAIN);
    lv_obj_set_style_border_color(obj,lv_color_make(255,255,255), LV_PART_MAIN);
    lv_obj_set_style_bg_color(obj,lv_color_make(0,0,0),LV_PART_MAIN);

    lv_obj_set_scrollbar_mode(obj, LV_SCROLLBAR_MODE_OFF);
    lv_obj_remove_flag(obj, LV_OBJ_FLAG_CLICKABLE);

    lv_obj_t * led= lv_led_create(obj);
    lv_obj_set_width(led,40);
    lv_obj_set_height(led,40);
    lv_obj_set_align(led, LV_ALIGN_TOP_MID);
    lv_led_set_color(led, lv_color_make(0,255,0));

    lv_obj_t * label= lv_label_create(obj);
    lv_obj_set_style_text_font(label, &consolas_20, 0);
    lv_label_set_text_fmt(label,"%s",v->name);
    lv_obj_add_style(label,&txt_style,LV_PART_MAIN);
    lv_obj_set_align(label, LV_ALIGN_BOTTOM_MID);
    lv_obj_set_style_pad_bottom(label,-5,LV_PART_MAIN);

    lv_led_off(led);

    l->obj=obj;
    l->led=led;
    l->label=label;
    l->id=id;

    return l;
}

static void create_font_samples(lv_obj_t *screen, int x, int y, int width, int height)
{
    lv_obj_t *box = lv_obj_create(screen);
    lv_obj_set_pos(box, x, y);
    lv_obj_set_size(box, width, height);
    lv_obj_remove_flag(box, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(box, lv_color_make(25, 30, 36), LV_PART_MAIN);
    lv_obj_set_style_border_color(box, lv_color_make(120, 130, 140), LV_PART_MAIN);
    lv_obj_set_style_border_width(box, 1, LV_PART_MAIN);
    lv_obj_set_style_radius(box, 0, LV_PART_MAIN);
    lv_obj_set_flex_flow(box, LV_FLEX_FLOW_COLUMN);

    lv_obj_t *title = lv_label_create(box);
    lv_label_set_text_static(title, "FONTS");
    lv_obj_set_style_text_font(title, &consolas_25, LV_PART_MAIN);
    lv_obj_set_style_text_color(title, lv_color_make(200, 200, 0), LV_PART_MAIN);

    static const struct { const lv_font_t *font; int size; } fonts[] = {{&consolas_15, 15}, {&consolas_20, 20},{&consolas_23, 23}, {&consolas_25, 25}, {&consolas_30, 30}, {&consolas_35, 35}, {&consolas_40, 40}, {&consolas_45, 45}, {&consolas_50, 50}};
    for(unsigned i = 0; i < sizeof(fonts) / sizeof(fonts[0]); i++) {
        lv_obj_t *label = lv_label_create(box);
        lv_label_set_text_fmt(label, "MX5NC Test font %d", fonts[i].size);
        lv_obj_set_style_text_font(label, fonts[i].font, LV_PART_MAIN);
        lv_obj_add_style(label, &txt_style, LV_PART_MAIN);
    }
}

void create_dash_input(lv_obj_t *screen)
{
    lv_obj_set_user_data(screen, "dash_input");

    int i,j,x,y,offset;

    init_styles();

    dash_screen=screen;
    lv_obj_set_style_bg_color(dash_screen, lv_color_make(0,0,0), LV_PART_MAIN);

    int x0=30;
    int y0=10+Y_ORIGIN;
    x=0;
    y=0;
    offset=125;


    for(i=0;i<NB_X;i++)
        for(j=0;j<NB_Y;j++)
        leds[x][y]=NULL;

    x=0;y=0;leds[x][y]=create_led(screen,x0+x*offset,y0+y*offset,BOO_SW);
    x=1;y=0;leds[x][y]=create_led(screen,x0+x*offset,y0+y*offset,CPP_SW);
    x=2;y=0;leds[x][y]=create_led(screen,x0+x*offset,y0+y*offset,INGEAR_SW);
    x=3;y=0;leds[x][y]=create_led(screen,x0+x*offset,y0+y*offset,PSP_SW);
    x=4;y=0;leds[x][y]=create_led(screen,x0+x*offset,y0+y*offset,BPA_SW);
    x=5;y=0;leds[x][y]=create_led(screen,x0+x*offset,y0+y*offset,ACCS_SW);

    x=0;y=1;leds[x][y]=create_led(screen,x0+x*offset,y0+y*offset,IDLE_SW);
    x=1;y=1;leds[x][y]=create_led(screen,x0+x*offset,y0+y*offset,PNP_SW);
    x=2;y=1;leds[x][y]=create_led(screen,x0+x*offset,y0+y*offset,HIDET_SW);
    x=3;y=1;leds[x][y]=create_led(screen,x0+x*offset,y0+y*offset,LAMBDA_SW);

    x=0;y=2;leds[x][y]=create_led(screen,x0+x*offset,y0+y*offset,FAN1);
    x=1;y=2;leds[x][y]=create_led(screen,x0+x*offset,y0+y*offset,FAN2);
    x=2;y=2;leds[x][y]=create_led(screen,x0+x*offset,y0+y*offset,FAN3);

    x=0;y=3;leds[x][y]=create_led(screen,x0+x*offset,y0+y*offset,IMTV);
    x=1;y=3;leds[x][y]=create_led(screen,x0+x*offset,y0+y*offset,IMRC);
    x=2;y=3;leds[x][y]=create_led(screen,x0+x*offset,y0+y*offset,MIL_SW);

    metric_box_create(&sccs_voltage_metric, screen, get_var(SCCS_V)->name, get_var(SCCS_V)->unit, 1090, 50+Y_ORIGIN);
    metric_box_create(&cruise_control_metric, screen, get_var(CC)->name, get_var(CC)->unit, 1090, 150+Y_ORIGIN);

    create_font_samples(screen, 600, 260+Y_ORIGIN, 670, LV_SIZE_CONTENT);
}

static void update_led(_led *led)
{
    int32_t val;


    if(led==NULL)
        return;

    _vars *v=get_var(led->id);

   // printf("update %s %f\n",v->name,v->value);

    if(v->value==1)
    {
    lv_led_on(led->led);
    }
    else
    {
        lv_led_off(led->led);
    }

}


void update_dash_input()
{

    int i,j;

    for(i=0;i<NB_X;i++)
        for(j=0;j<NB_Y;j++)
            {
                update_led( leds[i][j]);
            }

    metric_box_set_value(&sccs_voltage_metric, get_var(SCCS_V));
    metric_box_set_value(&cruise_control_metric, get_var(CC));
}