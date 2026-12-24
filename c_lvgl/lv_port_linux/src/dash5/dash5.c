#include "dash5.h"
#include "vars.h"
#include "widgets/rpm_gauge.h"

static rpm_gauge_t rpm_gauge_600;
static rpm_gauge_t rpm_gauge_400;

void create_dash5(lv_obj_t * screen)
{
    lv_obj_set_style_bg_color(screen, lv_color_black(), LV_PART_MAIN);

    rpm_gauge_create(&rpm_gauge_600, screen, 20, 100+Y_ORIGIN, 600);
    rpm_gauge_create(&rpm_gauge_400, screen, 760, 200+Y_ORIGIN, 400);
}

void update_dash5(void)
{
    _vars * rpm = get_var(RPM);

    rpm_gauge_set_value(&rpm_gauge_600, rpm->value, rpm->str);
    rpm_gauge_set_value(&rpm_gauge_400, rpm->value, rpm->str);
}