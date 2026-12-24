#include "dash_race.h"
#include "vars.h"
#include "widgets/gearbox_indicator.h"
#include "widgets/hgauge.h"
#include "widgets/rpm_vss_gauge.h"
#include <math.h>

#define DASH_RACE_WIDTH 1280
#define DASH_RACE_GAUGE_SIZE 650
#define DASH_RACE_GAUGE_X ((DASH_RACE_WIDTH - DASH_RACE_GAUGE_SIZE) / 2)
#define DASH_RACE_GAUGE_Y (((800 - DASH_RACE_GAUGE_SIZE) / 2-50) + Y_ORIGIN)
#define DASH_RACE_GEARBOX_X (DASH_RACE_WIDTH / 2 - 35)
#define DASH_RACE_GEARBOX_Y (210 + Y_ORIGIN)
#define DASH_RACE_HGAUGE_Y (20 + Y_ORIGIN)
#define DASH_RACE_HGAUGE_ROW_SPACING 90
#define DASH_RACE_HGAUGE_ROW_COUNT 7
#define DASH_RACE_HGAUGE_COLUMN_COUNT 2
#define DASH_RACE_LEFT_HGAUGE_X 10
#define DASH_RACE_HGAUGE_GAP 10

static rpm_vss_gauge_t rpm_vss_gauge;
static gearbox_indicator_t gearbox_indicator;
static hgauge_t hgauges[DASH_RACE_HGAUGE_ROW_COUNT][DASH_RACE_HGAUGE_COLUMN_COUNT];
static const int hgauge_variable_ids[DASH_RACE_HGAUGE_ROW_COUNT][DASH_RACE_HGAUGE_COLUMN_COUNT] = {
    {ECT, IAT},
    {OILP, OILT},
    {LOAD_CALC, INJDUTYCYCLE},
    {MAF, SPARKADV},
    {FT, VT_ACT},
    {EQ_RAT11, MAP},
    {TP, CAT11_DSD},
};

static int get_hgauge_width(int y)
{
    const int gauge_center_y = DASH_RACE_GAUGE_Y + DASH_RACE_GAUGE_SIZE / 2;
    const int gauge_radius = DASH_RACE_GAUGE_SIZE / 2;
    int distance_y = 0;

    if(y + HGAUGE_HEIGHT < gauge_center_y) distance_y = gauge_center_y - (y + HGAUGE_HEIGHT);
    else if(y > gauge_center_y) distance_y = y - gauge_center_y;

    int circle_extent_x = (int)ceil(sqrt((double)gauge_radius * gauge_radius - (double)distance_y * distance_y));
    int circle_left_x = DASH_RACE_WIDTH / 2 - circle_extent_x;
    return circle_left_x - DASH_RACE_HGAUGE_GAP - DASH_RACE_LEFT_HGAUGE_X;
}

void create_dash_race(lv_obj_t * screen)
{
    lv_obj_set_user_data(screen, "dash_race");
    lv_obj_set_style_bg_color(screen, lv_color_black(), LV_PART_MAIN);
    rpm_vss_gauge_create(&rpm_vss_gauge, screen,
                         DASH_RACE_GAUGE_X, DASH_RACE_GAUGE_Y, DASH_RACE_GAUGE_SIZE);
    gearbox_indicator_create(&gearbox_indicator, screen, DASH_RACE_GEARBOX_X, DASH_RACE_GEARBOX_Y);
    for(int row = 0; row < DASH_RACE_HGAUGE_ROW_COUNT; row++) {
        int y = DASH_RACE_HGAUGE_Y + row * DASH_RACE_HGAUGE_ROW_SPACING;
        int width = get_hgauge_width(y);
        const int column_x[DASH_RACE_HGAUGE_COLUMN_COUNT] = {DASH_RACE_LEFT_HGAUGE_X, DASH_RACE_WIDTH - DASH_RACE_LEFT_HGAUGE_X - width};
        for(int column = 0; column < DASH_RACE_HGAUGE_COLUMN_COUNT; column++) {
            hgauge_create(&hgauges[row][column], screen, column_x[column], y, width, get_var(hgauge_variable_ids[row][column]));
        }
    }
}

void update_dash_race(void)
{
    _vars * rpm = get_var(RPM);
    _vars * vss = get_var(VSS);

    rpm_vss_gauge_set_values(&rpm_vss_gauge, rpm->value, rpm->str, vss->str, get_var(VGPS)->str);
    gearbox_indicator_set_value(&gearbox_indicator, get_var(GEAR)->str);
    for(int row = 0; row < DASH_RACE_HGAUGE_ROW_COUNT; row++) {
        for(int column = 0; column < DASH_RACE_HGAUGE_COLUMN_COUNT; column++) {
            hgauge_set_value(&hgauges[row][column], get_var(hgauge_variable_ids[row][column]));
        }
    }
}