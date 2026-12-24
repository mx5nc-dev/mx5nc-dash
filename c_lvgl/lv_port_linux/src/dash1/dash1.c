#include "dash1.h"
#include "vars.h"
#include "widgets/gearbox_indicator.h"
#include "widgets/rpm_bar.h"
#include "widgets/text_box.h"

static lv_obj_t *dash_screen=NULL;

static text_box_t text_boxes[7][4];  //Colonnes / lignes
static gearbox_indicator_t gearbox_indicator;
static dash1_rpm_bar_t rpm_bar;

void create_dash1(lv_obj_t *screen)
{

    int x,y,offset;

    dash_screen=screen;
    lv_obj_set_style_bg_color(dash_screen, lv_color_make(0,0,0), LV_PART_MAIN);

    x=0;
    y=220+Y_ORIGIN;
    offset=180;

    _vars *v;

    v=get_var(RPM);text_box_create(&text_boxes[0][0],dash_screen,v->name,v->unit,x+0*offset,y);
    v=get_var(VSS);text_box_create(&text_boxes[1][0],dash_screen,v->name,v->unit,x+1*offset,y);
    v=get_var(MAP);text_box_create(&text_boxes[2][0],dash_screen,v->name,v->unit,x+2*offset,y);

    v=get_var(MAF);dash1_text_box_create(&text_boxes[4][0],dash_screen,v->name,v->unit,x+4*offset,y);
    v=get_var(EQ_RAT11);dash1_text_box_create(&text_boxes[5][0],dash_screen,v->name,v->unit,x+5*offset,y);
    v=get_var(FT);dash1_text_box_create(&text_boxes[6][0],dash_screen,v->name,v->unit,x+6*offset,y);

    y=y+120;
    v=get_var(OILP);dash1_text_box_create(&text_boxes[0][1],dash_screen,v->name,v->unit,x+0*offset,y);
    v=get_var(LOAD_CALC);dash1_text_box_create(&text_boxes[1][1],dash_screen,v->name,v->unit,x+1*offset,y);
    v=get_var(INJDUTYCYCLE);dash1_text_box_create(&text_boxes[2][1],dash_screen,v->name,v->unit,x+2*offset,y);
    v=get_var(FUEL_PW);dash1_text_box_create(&text_boxes[3][1],dash_screen,v->name,v->unit,x+3*offset,y);
    v=get_var(SPARKADV);dash1_text_box_create(&text_boxes[4][1],dash_screen,v->name,v->unit,x+4*offset,y);
    v=get_var(VT_ACT);dash1_text_box_create(&text_boxes[5][1],dash_screen,v->name,v->unit,x+5*offset,y);
    v=get_var(KNOCKR);dash1_text_box_create(&text_boxes[6][1],dash_screen,v->name,v->unit,x+6*offset,y);


    y=y+120;
    v=get_var(OILT);dash1_text_box_create(&text_boxes[0][2],dash_screen,v->name,v->unit,x+0*offset,y);
    v=get_var(ECT);dash1_text_box_create(&text_boxes[1][2],dash_screen,v->name,v->unit,x+1*offset,y);
    v=get_var(IAT);dash1_text_box_create(&text_boxes[2][2],dash_screen,v->name,v->unit,x+2*offset,y);
    v=get_var(TP);dash1_text_box_create(&text_boxes[3][2],dash_screen,v->name,v->unit,x+3*offset,y);
    v=get_var(ETC_DSD_DEG);dash1_text_box_create(&text_boxes[4][2],dash_screen,v->name,v->unit,x+4*offset,y);
    v=get_var(ETC_ACT_DEG);dash1_text_box_create(&text_boxes[5][2],dash_screen,v->name,v->unit,x+5*offset,y);
    v=get_var(HIDET_SW);dash1_text_box_create(&text_boxes[6][2],dash_screen,v->name,v->unit,x+6*offset,y);


    y=y+120;
    v=get_var(CAT11_DSD);dash1_text_box_create(&text_boxes[0][3],dash_screen,v->name,v->unit,x+0*offset,y);
    v=get_var(FAN);dash1_text_box_create(&text_boxes[1][3],dash_screen,v->name,v->unit,x+1*offset,y);
    v=get_var(IMRC);dash1_text_box_create(&text_boxes[2][3],dash_screen,v->name,v->unit,x+2*offset,y);
    v=get_var(INGEAR_SW);dash1_text_box_create(&text_boxes[3][3],dash_screen,v->name,v->unit,x+3*offset,y);
    v=get_var(BOO_SW);dash1_text_box_create(&text_boxes[4][3],dash_screen,v->name,v->unit,x+4*offset,y);
    v=get_var(IDLE);dash1_text_box_create(&text_boxes[5][3],dash_screen,v->name,v->unit,x+5*offset,y);
    v=get_var(VPWR);dash1_text_box_create(&text_boxes[6][3],dash_screen,v->name,v->unit,x+6*offset,y);


    v=get_var(RPM);
    dash1_rpm_bar_create(&rpm_bar, dash_screen, v->min, v->max);

    gearbox_indicator_create(&gearbox_indicator, dash_screen, 605, 151+Y_ORIGIN);

}


void update_dash1()
{


    //lv_log("update_my_dash");
    _vars *v;


    v=get_var(RPM);dash1_text_box_set_value(&text_boxes[0][0],v);dash1_rpm_bar_set_value(&rpm_bar,v->value);
    v=get_var(VSS);dash1_text_box_set_value(&text_boxes[1][0],v);
    v=get_var(MAP);dash1_text_box_set_value(&text_boxes[2][0],v);

    v=get_var(MAF);dash1_text_box_set_value(&text_boxes[4][0],v);
    v=get_var(EQ_RAT11);dash1_text_box_set_value(&text_boxes[5][0],v);
    v=get_var(FT);dash1_text_box_set_value(&text_boxes[6][0],v);


    v=get_var(OILP);dash1_text_box_set_value(&text_boxes[0][1],v);
    v=get_var(LOAD_CALC);dash1_text_box_set_value(&text_boxes[1][1],v);
    v=get_var(INJDUTYCYCLE);dash1_text_box_set_value(&text_boxes[2][1],v);
    v=get_var(FUEL_PW);dash1_text_box_set_value(&text_boxes[3][1],v);
    v=get_var(SPARKADV);dash1_text_box_set_value(&text_boxes[4][1],v);
    v=get_var(VT_ACT);dash1_text_box_set_value(&text_boxes[5][1],v);
    v=get_var(KNOCKR);dash1_text_box_set_value(&text_boxes[6][1],v);



    v=get_var(OILT);dash1_text_box_set_value(&text_boxes[0][2],v);
    v=get_var(ECT);dash1_text_box_set_value(&text_boxes[1][2],v);
    v=get_var(IAT);dash1_text_box_set_value(&text_boxes[2][2],v);
    v=get_var(TP);dash1_text_box_set_value(&text_boxes[3][2],v);
    v=get_var(ETC_DSD_DEG);dash1_text_box_set_value(&text_boxes[4][2],v);
    v=get_var(ETC_ACT_DEG);dash1_text_box_set_value(&text_boxes[5][2],v);
    v=get_var(HIDET_SW);dash1_text_box_set_value(&text_boxes[6][2],v);


    v=get_var(CAT11_DSD);dash1_text_box_set_value(&text_boxes[0][3],v);
    v=get_var(FAN);dash1_text_box_set_value(&text_boxes[1][3],v);
    v=get_var(IMRC);dash1_text_box_set_value(&text_boxes[2][3],v);
    v=get_var(INGEAR_SW);dash1_text_box_set_value(&text_boxes[3][3],v);
    v=get_var(BOO_SW);dash1_text_box_set_value(&text_boxes[4][3],v);
    v=get_var(IDLE);dash1_text_box_set_value(&text_boxes[5][3],v);
    v=get_var(VPWR);dash1_text_box_set_value(&text_boxes[6][3],v);



    v=get_var(GEAR);gearbox_indicator_set_value(&gearbox_indicator,v->str);



}