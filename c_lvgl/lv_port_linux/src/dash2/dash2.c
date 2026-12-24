#include "dash2.h"
#include "vars.h"
#include "widgets/gearbox_indicator.h"
#include "widgets/rpm_gauge.h"
#include "widgets/text_box.h"
#include "widgets/vss_gauge.h"

static lv_obj_t * dash_screen = NULL;

static text_box_t text_boxes[4];
static gearbox_indicator_t gearbox_indicator;
static rpm_gauge_t rpm_gauge;
static vss_gauge_t vss_gauge;

void create_dash2(lv_obj_t * screen)
{
    dash_screen = screen;
    lv_obj_set_style_bg_color(dash_screen, lv_color_black(), LV_PART_MAIN);

    _vars * variable;

    variable = get_var(MAF);
    text_box_create(&text_boxes[0], dash_screen, variable->name, variable->unit, 450, 60+Y_ORIGIN);
    variable = get_var(ECT);
    text_box_create(&text_boxes[1], dash_screen, variable->name, variable->unit, 625, 60+Y_ORIGIN);
    variable = get_var(OILP);
    text_box_create(&text_boxes[2], dash_screen, variable->name, variable->unit, 550, 190+Y_ORIGIN);
    variable = get_var(FT);
    text_box_create(&text_boxes[3], dash_screen, variable->name, variable->unit, 565, 500+Y_ORIGIN);

    rpm_gauge_create(&rpm_gauge, dash_screen, 10, 100+Y_ORIGIN, 580);
    vss_gauge_create(&vss_gauge, dash_screen, 690, 100+Y_ORIGIN);
    gearbox_indicator_create(&gearbox_indicator, dash_screen, 262, 279+Y_ORIGIN);
}

void update_dash2(void)
{
    _vars * variable;

    variable = get_var(MAF);
    text_box_set_value(&text_boxes[0], variable);
    variable = get_var(ECT);
    text_box_set_value(&text_boxes[1], variable);
    variable = get_var(OILP);
    text_box_set_value(&text_boxes[2], variable);
    variable = get_var(FT);
    text_box_set_value(&text_boxes[3], variable);

    variable = get_var(GEAR);
    gearbox_indicator_set_value(&gearbox_indicator, variable->str);

    variable = get_var(RPM);
    rpm_gauge_set_value(&rpm_gauge, variable->value, variable->str);

    variable = get_var(VSS);
    vss_gauge_set_value(&vss_gauge, variable->value, variable->str);
}