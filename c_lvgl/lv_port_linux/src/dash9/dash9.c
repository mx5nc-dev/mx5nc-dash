#include "dash9.h"
#include "vars.h"
#include "widgets/fuel_trim_gauge.h"
#include "widgets/gearbox_indicator.h"
#include "widgets/lambda_vgauge.h"
#include "widgets/led_indicator.h"
#include "widgets/metric_box.h"
#include "widgets/rpm_vss_gauge.h"
#include "widgets/vss_hgauge.h"

#define DASH9_SCREEN_WIDTH 1280
#define DASH9_GRID_RIGHT_MARGIN 20
#define DASH9_METRIC_ROWS 4
#define DASH9_METRIC_COLUMNS 3
#define DASH9_METRIC_GAP 5
#define DASH9_LED_ROWS 2
#define DASH9_LED_COLUMNS 4
#define DASH9_Y_SHIFT 40 /* applied to every widget except vss_hgauge */
#define DASH9_METRIC_GRID_Y (130 + DASH9_Y_SHIFT + Y_ORIGIN)
#define DASH9_LED_GRID_Y (515 + DASH9_Y_SHIFT + Y_ORIGIN)
#define DASH9_EMPTY_CELL -1

static vss_hgauge_t vss_hgauge;
static rpm_vss_gauge_t rpm_vss_gauge;
static fuel_trim_gauge_t fuel_trim_gauge;
static gearbox_indicator_t gearbox_indicator;
static lambda_vgauge_t lambda_vgauge;
static metric_box_t metrics[DASH9_METRIC_ROWS][DASH9_METRIC_COLUMNS];
static led_indicator_t leds[DASH9_LED_ROWS][DASH9_LED_COLUMNS];

static const int metric_grid[DASH9_METRIC_ROWS][DASH9_METRIC_COLUMNS] = {
    {ECT, OILT, OILP},
    {FT, MAF, KNOCKR},
    {INJDUTYCYCLE, MAP, TP},
    {LOAD_ABS, SPARKADV, VPWR}
};
static const int led_grid[DASH9_LED_ROWS][DASH9_LED_COLUMNS] = {
    {CLOSED_LOOP, HIDET_SW, IMRC, IMTV},
    {DASH9_EMPTY_CELL, FAN1, FAN2, FAN3}
};

void create_dash9(lv_obj_t * screen)
{
    int metric_width;
    int metric_height;
    int led_width;
    int led_height;
    metric_box_get_size(&metric_width, &metric_height);
    led_indicator_get_size(&led_width, &led_height);

    int metric_grid_x = DASH9_SCREEN_WIDTH - DASH9_GRID_RIGHT_MARGIN - DASH9_METRIC_COLUMNS * metric_width - (DASH9_METRIC_COLUMNS - 1) * DASH9_METRIC_GAP;
    int led_grid_x = DASH9_SCREEN_WIDTH - DASH9_GRID_RIGHT_MARGIN - DASH9_LED_COLUMNS * led_width;

    lv_obj_set_style_bg_color(screen, lv_color_make(10, 12, 15), LV_PART_MAIN);
    vss_hgauge_create(&vss_hgauge, screen, 128, 17 + Y_ORIGIN, 1024, 60);
    rpm_vss_gauge_create(&rpm_vss_gauge, screen, 20, 120 + DASH9_Y_SHIFT + Y_ORIGIN, 550);
    gearbox_indicator_create(&gearbox_indicator, screen, 262, 279 + DASH9_Y_SHIFT + Y_ORIGIN);
    lambda_vgauge_create(&lambda_vgauge, screen, 590, 155 + DASH9_Y_SHIFT + Y_ORIGIN, LAMBDA_VGAUGE_DEFAULT_SIZE);
    fuel_trim_gauge_create(&fuel_trim_gauge, screen, 515, 530 + DASH9_Y_SHIFT + Y_ORIGIN);

    for(int row = 0; row < DASH9_METRIC_ROWS; row++) {
        for(int col = 0; col < DASH9_METRIC_COLUMNS; col++) {
            _vars * variable = get_var(metric_grid[row][col]);
            metric_box_create(&metrics[row][col], screen, variable->name, variable->unit, metric_grid_x + col * (metric_width + DASH9_METRIC_GAP), DASH9_METRIC_GRID_Y + row * metric_height);
        }
    }

    for(int row = 0; row < DASH9_LED_ROWS; row++) {
        for(int col = 0; col < DASH9_LED_COLUMNS; col++) {
            if(led_grid[row][col] == DASH9_EMPTY_CELL) continue;
            _vars * variable = get_var(led_grid[row][col]);
            led_indicator_create(&leds[row][col], screen, variable->name, variable->type, led_grid_x + col * led_width, DASH9_LED_GRID_Y + row * led_height);
        }
    }
}

void update_dash9(void)
{
    _vars * rpm = get_var(RPM);
    _vars * vss = get_var(VSS);
    _vars * gear = get_var(GEAR);
    _vars * lambda = get_var(EQ_RAT11);
    _vars * fuel_trim = get_var(FT);

    rpm_vss_gauge_set_values(&rpm_vss_gauge, rpm->value, rpm->str, vss->str, get_var(VGPS)->str);
    gearbox_indicator_set_value(&gearbox_indicator, gear->str);
    lambda_vgauge_set_value(&lambda_vgauge, lambda->value, lambda->str);
    fuel_trim_gauge_set_value(&fuel_trim_gauge, fuel_trim);

    vss_hgauge_set_value(&vss_hgauge, vss->value);

    for(int row = 0; row < DASH9_METRIC_ROWS; row++) {
        for(int col = 0; col < DASH9_METRIC_COLUMNS; col++) {
            _vars * variable = get_var(metric_grid[row][col]);
            metric_box_set_value(&metrics[row][col], variable);
        }
    }

    for(int row = 0; row < DASH9_LED_ROWS; row++) {
        for(int col = 0; col < DASH9_LED_COLUMNS; col++) {
            if(led_grid[row][col] == DASH9_EMPTY_CELL) continue;
            _vars * variable = get_var(led_grid[row][col]);
            led_indicator_set_value(&leds[row][col], variable);
        }
    }
}
