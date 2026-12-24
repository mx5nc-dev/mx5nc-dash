#include "dash_main.h"
#include "vars.h"
#include "widgets/fuel_trim_dial.h"
#include "widgets/gearbox_indicator.h"
#include "widgets/lambda_hgauge.h"
#include "widgets/led_indicator.h"
#include "widgets/metric_box.h"
#include "widgets/rpm_vss_gauge.h"
#include "widgets/vss_hgauge.h"

#define DASH_MAIN_SCREEN_WIDTH 1280
#define DASH_MAIN_GRID_RIGHT_MARGIN 20
#define DASH_MAIN_METRIC_ROWS 4
#define DASH_MAIN_METRIC_COLUMNS 4
#define DASH_MAIN_METRIC_GAP 5
#define DASH_MAIN_LED_COUNT 7
#define DASH_MAIN_GAUGE_SHIFT 90
#define DASH_MAIN_GAUGE_SIZE 550
#define DASH_MAIN_LED_STEP 75
#define DASH_MAIN_MIDDLE_LED_STEP 80
#define DASH_MAIN_MIDDLE_LED_X (DASH_MAIN_GAUGE_SIZE / 2 - 60)
#define DASH_MAIN_MIDDLE_LED_Y (Y_ORIGIN + DASH_MAIN_GAUGE_SHIFT + DASH_MAIN_GAUGE_SIZE / 2 - 40)



#define DASH_MAIN_METRIC_GRID_Y (Y_ORIGIN+3)


static vss_hgauge_t vss_hgauge;
static rpm_vss_gauge_t rpm_vss_gauge;
static fuel_trim_dial_t fuel_trim_dial;
static gearbox_indicator_t gearbox_indicator;
static lambda_hgauge_t lambda_hgauge;
static metric_box_t metrics[DASH_MAIN_METRIC_ROWS][DASH_MAIN_METRIC_COLUMNS];
static metric_box_t spartan_lambda_metric;
static led_indicator_t leds[DASH_MAIN_LED_COUNT];

static const int metric_grid[DASH_MAIN_METRIC_ROWS][DASH_MAIN_METRIC_COLUMNS] = {
    {ECT, OILT, OILP,MAP },
    {lOAD_UNCORR, FUEL_PW, INJDUTYCYCLE,SPARKADV  },
    {MAF, APP, VT_ACT ,CAT11_DSD },
    {KNOCKR,KNOCKR_ACC, UNUSED, ODO }
};

typedef struct {
    int id;
    int x;
    int y;
    const char * title; /* NULL: variable name */
    bool inverted;      /* LED on when the variable is 0 */
} dash_main_led_t;

/* Individually positioned (not a grid): tweak x/y per LED as needed. */
static const dash_main_led_t led_defs[DASH_MAIN_LED_COUNT] = {
    {MIL_SW, 10, Y_ORIGIN + 5},
    {FAN1, 10 + 2 * DASH_MAIN_LED_STEP, Y_ORIGIN + 5},
    {FAN2, 10 + 3 * DASH_MAIN_LED_STEP, Y_ORIGIN + 5},
    {FAN3, 10 + 4 * DASH_MAIN_LED_STEP, Y_ORIGIN + 5},
    {CLOSED_LOOP, DASH_MAIN_MIDDLE_LED_X - DASH_MAIN_MIDDLE_LED_STEP, DASH_MAIN_MIDDLE_LED_Y},
    {IDLE_SW, DASH_MAIN_MIDDLE_LED_X, DASH_MAIN_MIDDLE_LED_Y, "IDLE", true},
    {HIDET_SW, DASH_MAIN_MIDDLE_LED_X + DASH_MAIN_MIDDLE_LED_STEP, DASH_MAIN_MIDDLE_LED_Y},
};

void create_dash_main(lv_obj_t * screen)
{
    lv_obj_set_user_data(screen, "dash_main");
    int metric_width;
    int metric_height;
    metric_box_get_size(&metric_width, &metric_height);

    int metric_grid_x = DASH_MAIN_SCREEN_WIDTH - DASH_MAIN_GRID_RIGHT_MARGIN - DASH_MAIN_METRIC_COLUMNS * metric_width - (DASH_MAIN_METRIC_COLUMNS - 1) * DASH_MAIN_METRIC_GAP;

    lv_obj_set_style_bg_color(screen, lv_color_make(10, 12, 15), LV_PART_MAIN);
    vss_hgauge_create(&vss_hgauge, screen, 128, 755, 1024, 45);
    rpm_vss_gauge_create(&rpm_vss_gauge, screen, 0, Y_ORIGIN + DASH_MAIN_GAUGE_SHIFT, DASH_MAIN_GAUGE_SIZE);
    gearbox_indicator_create(&gearbox_indicator, screen, 240, 250 + DASH_MAIN_GAUGE_SHIFT);
    lambda_hgauge_create(&lambda_hgauge, screen, 840, 390 + Y_ORIGIN, 400);
    fuel_trim_dial_create(&fuel_trim_dial, screen, 565, 460);

    for(int row = 0; row < DASH_MAIN_METRIC_ROWS; row++) {
        for(int col = 0; col < DASH_MAIN_METRIC_COLUMNS; col++) {
            if(metric_grid[row][col] == UNUSED) continue;
            _vars * variable = get_var(metric_grid[row][col]);
            metric_box_create(&metrics[row][col], screen, variable->name, variable->unit, metric_grid_x + col * (metric_width + DASH_MAIN_METRIC_GAP), DASH_MAIN_METRIC_GRID_Y + row * (metric_height+DASH_MAIN_METRIC_GAP));
        }
    }



    for(int i = 0; i < DASH_MAIN_LED_COUNT; i++) {
        _vars * variable = get_var(led_defs[i].id);
        led_indicator_create(&leds[i], screen, led_defs[i].title ? led_defs[i].title : variable->name, variable->type, led_defs[i].x, led_defs[i].y);
    }
}

void update_dash_main(void)
{
    _vars * rpm = get_var(RPM);
    _vars * vss = get_var(VSS);
    _vars * gear = get_var(GEAR);
    _vars * lsu = get_var(SPARTAN_LAMBDA);
    _vars * fuel_trim = get_var(FT);

    rpm_vss_gauge_set_values(&rpm_vss_gauge, rpm->value, rpm->str, vss->str, get_var(VGPS2)->str);
    gearbox_indicator_set_value(&gearbox_indicator, gear->str);
    lambda_hgauge_set_values(&lambda_hgauge, get_var(EQ_RAT11)->value, get_var(EQ_RAT11)->str, lsu->value, lsu->str);
    fuel_trim_dial_set_value(&fuel_trim_dial, fuel_trim, get_var(LTFT), get_var(STFT));

    vss_hgauge_set_value(&vss_hgauge, vss->value);

    for(int row = 0; row < DASH_MAIN_METRIC_ROWS; row++) {
        for(int col = 0; col < DASH_MAIN_METRIC_COLUMNS; col++) {
            if(metric_grid[row][col] == UNUSED) continue;
            _vars * variable = get_var(metric_grid[row][col]);
            metric_box_set_value(&metrics[row][col], variable);
        }
    }



    for(int i = 0; i < DASH_MAIN_LED_COUNT; i++) {
        _vars * variable = get_var(led_defs[i].id);
        _vars shown;
        if(led_defs[i].inverted) {
            shown = *variable;
            shown.value = variable->value == 0 ? 1 : 0;
            variable = &shown;
        }
        led_indicator_set_value(&leds[i], variable);
    }
}
