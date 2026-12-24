#include <stdlib.h>

#include "dash3.h"
#include "vars.h"


static lv_obj_t *dash_screen=NULL;

static lv_obj_t* bars[16];

static lv_draw_rect_dsc_t dsc;
static lv_layer_t layer;
static lv_obj_t * canvas;
static int last_rpm_value = -1;
static int last_rpm_height = -1;

static lv_style_t txt_style;

static void init_styles()
{

    lv_style_init(&txt_style);
    lv_style_set_text_color(&txt_style, lv_color_make(255,255,255) );



}

static lv_obj_t *create_rpm_bar(lv_obj_t *screen)
{

    static lv_style_t style_indic;
    static lv_style_t style_bar;



    lv_style_init(&style_indic);
    lv_style_init(&style_bar);


    lv_style_set_radius(&style_bar, 0);
    lv_style_set_bg_color(&style_bar, lv_color_make(150,150,150));

    lv_style_set_bg_opa(&style_indic, LV_OPA_COVER);
    lv_style_set_bg_color(&style_indic, lv_color_make(200,0,0));
    lv_style_set_bg_grad_color(&style_indic, lv_color_make(0,200,0));
    lv_style_set_bg_grad_dir(&style_indic, LV_GRAD_DIR_VER);
    lv_style_set_radius(&style_indic, 0);

    lv_obj_t *bar = lv_bar_create(screen);
    lv_bar_set_orientation(bar,LV_BAR_ORIENTATION_VERTICAL);

    lv_obj_add_style(bar, &style_indic, LV_PART_INDICATOR);
    lv_obj_add_style(bar, &style_bar, LV_PART_MAIN);
    //lv_obj_add_style(bar, &style_bar, LV_PART_INDICATOR);
    lv_bar_set_mode(bar,LV_BAR_MODE_NORMAL);


    lv_obj_set_size(bar, 60, 550);
    lv_obj_set_x(bar,50);
    lv_obj_set_y(bar,100+Y_ORIGIN);


    static lv_style_t bar_border;
    lv_style_init(&bar_border);
    lv_style_set_border_width(&bar_border, 2);
    lv_style_set_border_color(&bar_border, lv_color_make(255, 255, 255));
    lv_obj_add_style(bar,&bar_border,LV_PART_MAIN);
    lv_obj_add_style(bar,&bar_border,LV_PART_INDICATOR);
    _vars *v;
    v=get_var(RPM);

    lv_bar_set_range(bar, v->min, v->max);
    //lv_bar_set_range(bar, , 100);


   // lv_obj_add_event_cb(bar, bar_event_cb, LV_EVENT_DRAW_MAIN_END, NULL);



    return bar;
}

static lv_obj_t *create_vertical_gauge(lv_obj_t *screen)
{

    /*Create a buffer for the canvas*/
    LV_DRAW_BUF_DEFINE_STATIC(draw_buf, 60, 550, LV_COLOR_FORMAT_ARGB8888);
    LV_DRAW_BUF_INIT_STATIC(draw_buf);

    /*Create a canvas and initialize its palette*/
    canvas = lv_canvas_create(screen);
    lv_canvas_set_draw_buf(canvas, &draw_buf);
    lv_canvas_fill_bg(canvas, lv_color_make(80,80,80), LV_OPA_COVER);
    lv_obj_set_x(canvas,150);
    lv_obj_set_y(canvas,100+Y_ORIGIN);

    static lv_style_t canvas_border;
    lv_style_init(&canvas_border);
    lv_style_set_border_width(&canvas_border, 2);
    lv_style_set_border_color(&canvas_border, lv_color_make(255, 255, 255));
    lv_obj_add_style(canvas,&canvas_border,LV_PART_MAIN);




    lv_canvas_init_layer(canvas, &layer);


    lv_draw_rect_dsc_init(&dsc);

    dsc.border_width = 0;
    dsc.radius = 0;






    return canvas;
}

typedef struct
{
    lv_obj_t *obj;
    lv_obj_t *arc;
    lv_obj_t *label;
    int id;
}_gauge;

#define NB_X 6
#define NB_Y 4

static _gauge *gauges[NB_X][NB_Y];

static _gauge * create_gauge(lv_obj_t *screen, int x, int y,int id)
{
    _gauge *gauge=(_gauge*)malloc(sizeof(_gauge));

    _vars *v=get_var(id);

    lv_obj_t *obj=lv_obj_create(screen);
    lv_obj_set_width(obj,150);
    lv_obj_set_height(obj,150);
    lv_obj_set_x(obj,x);
    lv_obj_set_y(obj,y);
    lv_obj_set_style_border_width(obj,0,LV_PART_MAIN);
    lv_obj_set_style_radius(obj,0,LV_PART_MAIN);
    lv_obj_set_style_border_color(obj,lv_color_make(0,255,255), LV_PART_MAIN);
    lv_obj_set_style_bg_color(obj,lv_color_make(20,20,20),LV_PART_MAIN);

    lv_obj_set_scrollbar_mode(obj, LV_SCROLLBAR_MODE_OFF);
    lv_obj_remove_flag(obj, LV_OBJ_FLAG_CLICKABLE);

    int arc_size=148;

    lv_obj_t * arc= lv_arc_create(obj);
    lv_obj_set_width(arc,arc_size);
    lv_obj_set_height(arc,arc_size);
    lv_obj_set_align(arc, LV_ALIGN_CENTER);


    lv_arc_set_rotation(arc, 90);

    lv_obj_set_style_border_width(arc,0,LV_PART_MAIN);
    lv_obj_set_style_border_color(arc,lv_color_make(255,0,0), LV_PART_MAIN);

    lv_arc_set_mode(arc, v->arc_mode);

    lv_obj_set_style_arc_color(arc, lv_color_make(70,70,70), LV_PART_MAIN);
    lv_obj_set_style_arc_color(arc, v->color, LV_PART_INDICATOR);
    lv_obj_set_style_arc_rounded(arc, false, LV_PART_MAIN);
    lv_obj_set_style_arc_rounded(arc, false, LV_PART_INDICATOR);

    lv_obj_remove_style(arc, NULL, LV_PART_KNOB);
    lv_obj_remove_flag(arc, LV_OBJ_FLAG_CLICKABLE);


    lv_arc_set_bg_start_angle(arc, 0);
    lv_arc_set_bg_end_angle(arc, 270);

    lv_arc_set_range(arc,v->min*v->multiplier,v->max*v->multiplier);



    lv_obj_set_style_arc_width(arc, 30, LV_PART_INDICATOR);
    lv_obj_set_style_arc_width(arc, 30, LV_PART_MAIN);


    lv_obj_t * label= lv_label_create(obj);
    lv_obj_set_style_text_font(label, &consolas_25, 0);
    lv_label_set_text_fmt(label,"%s",v->name);
    lv_obj_add_style(label,&txt_style,LV_PART_MAIN);
    lv_obj_set_align(label, LV_ALIGN_BOTTOM_RIGHT);
    lv_obj_set_style_pad_bottom(label,-5,LV_PART_MAIN);


    label= lv_label_create(obj);
    lv_obj_set_style_text_font(label, &consolas_35, 0);
    lv_label_set_text_fmt(label,"%s","-");
    lv_obj_add_style(label,&txt_style,LV_PART_MAIN);
    lv_obj_set_align(label, LV_ALIGN_BOTTOM_RIGHT);
    lv_obj_set_style_pad_bottom(label,20,LV_PART_MAIN);


    gauge->obj=obj;
    gauge->arc=arc;
    gauge->label=label;
    gauge->id=id;

    return gauge;
}

static void update_gauge(_gauge *gauge)
{
    int32_t val;


    if(gauge==NULL)
        return;

        _vars *v=get_var(gauge->id);

    val=v->value*v->multiplier;


    if(v->arc_mode==LV_ARC_MODE_SYMMETRICAL)
    {

        int32_t mid=(((v->max+v->min)*v->multiplier)/2);
        int32_t tol=v->tolerance*v->multiplier;

       // printf("min=%f max=%f mid=%d tol=%d v=%d\n",v->min,v->max,mid,tol,val);

        if(val<mid-tol)
        {
            lv_obj_set_style_arc_color(gauge->arc, v->color_below, LV_PART_INDICATOR);
        }
        else if(val>mid+tol)
        {
            lv_obj_set_style_arc_color(gauge->arc, v->color_over, LV_PART_INDICATOR);
        }
        else
        {
            lv_obj_set_style_arc_color(gauge->arc, v->color, LV_PART_INDICATOR);
        }
    }
    else
    {
        int32_t warn_over=v->warn_over*v->multiplier;
        int32_t warn_below=v->warn_below*v->multiplier;

        if(val>warn_over)
        {
            lv_obj_set_style_arc_color(gauge->arc, v->color_over, LV_PART_INDICATOR);
        }
        else if(val<warn_below)
        {
            lv_obj_set_style_arc_color(gauge->arc, v->color_below, LV_PART_INDICATOR);
        }
        else
        {
            lv_obj_set_style_arc_color(gauge->arc, v->color, LV_PART_INDICATOR);
        }
    }


    lv_arc_set_value(gauge->arc,val);



    lv_label_set_text_fmt(gauge->label,"%s",v->str);
    //printf("%s %s\n",v->name,v->str);
}

void create_dash3(lv_obj_t *screen)
{

    int x,y,offset;
    int i,j;

    dash_screen=screen;
    lv_obj_set_style_bg_color(dash_screen, lv_color_make(0,0,0), LV_PART_MAIN);
    init_styles();

    bars[0]=create_rpm_bar(screen);

    create_vertical_gauge(screen);

    int x0=250;
    int y0=50+Y_ORIGIN;
    x=0;
    y=0;
    offset=160;


    for(i=0;i<NB_X;i++)
        for(j=0;j<NB_Y;j++)
            gauges[x][y]=NULL;

    x=0;y=0;gauges[x][y]=create_gauge(screen,x0+x*offset,y0+y*offset,RPM);
    x=1;y=0;gauges[x][y]=create_gauge(screen,x0+x*offset,y0+y*offset,VSS);
    x=2;y=0;gauges[x][y]=create_gauge(screen,x0+x*offset,y0+y*offset,LOAD_ABS);
    x=3;y=0;gauges[x][y]=create_gauge(screen,x0+x*offset,y0+y*offset,LOAD_CALC);
    x=4;y=0;gauges[x][y]=create_gauge(screen,x0+x*offset,y0+y*offset,lOAD_UNCORR);
    x=5;y=0;gauges[x][y]=create_gauge(screen,x0+x*offset,y0+y*offset,APP);

    x=0;y=1;gauges[x][y]=create_gauge(screen,x0+x*offset,y0+y*offset,MAP);
    x=1;y=1;gauges[x][y]=create_gauge(screen,x0+x*offset,y0+y*offset,MAF);
    x=2;y=1;gauges[x][y]=create_gauge(screen,x0+x*offset,y0+y*offset,EQ_RAT11);
    x=3;y=1;gauges[x][y]=create_gauge(screen,x0+x*offset,y0+y*offset,SPARKADV);
    x=4;y=1;gauges[x][y]=create_gauge(screen,x0+x*offset,y0+y*offset,VT_ACT);


    x=0;y=2;gauges[x][y]=create_gauge(screen,x0+x*offset,y0+y*offset,OILT);
    x=1;y=2;gauges[x][y]=create_gauge(screen,x0+x*offset,y0+y*offset,ECT);
    x=2;y=2;gauges[x][y]=create_gauge(screen,x0+x*offset,y0+y*offset,IAT);
    x=3;y=2;gauges[x][y]=create_gauge(screen,x0+x*offset,y0+y*offset,CAT11_DSD);

    x=0;y=3;gauges[x][y]=create_gauge(screen,x0+x*offset,y0+y*offset,INJDUTYCYCLE);
    x=1;y=3;gauges[x][y]=create_gauge(screen,x0+x*offset,y0+y*offset,FT);

}


void update_dash3()
{


    //lv_log("update_my_dash");
    _vars *v;

    v=get_var(RPM);
    int rpm_value = (int)v->value;
    if(rpm_value != last_rpm_value) {
        lv_bar_set_value(bars[0],rpm_value,LV_ANIM_OFF);
        last_rpm_value = rpm_value;
    }



    int height = v->max > 0 ? (int)(v->value * 550 / v->max) : 0;
    if(height != last_rpm_height) {
        lv_canvas_fill_bg(canvas, lv_color_make(80,80,80), LV_OPA_COVER);
        lv_area_t coords = {0, 550-height, 60, 550};
        dsc.bg_color = lv_color_make(0,255,0);
        lv_draw_rect(&layer, &dsc, &coords);
        lv_canvas_finish_layer(canvas, &layer);
        last_rpm_height = height;
    }

    int i,j;

    for(i=0;i<NB_X;i++)
        for(j=0;j<NB_Y;j++)
            {
                update_gauge( gauges[i][j]);
            }




}