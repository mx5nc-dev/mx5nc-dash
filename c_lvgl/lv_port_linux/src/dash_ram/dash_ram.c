#include "dash_ram.h"
#include "vars.h"

LV_FONT_DECLARE(consolas_25)

#define DASH_RAM_WINDOW_MS 15000
#define DASH_RAM_SAMPLE_MS 50
#define DASH_RAM_POINT_COUNT (DASH_RAM_WINDOW_MS / DASH_RAM_SAMPLE_MS)
#define DASH_RAM_MARGIN 10
#define DASH_RAM_CHART_GAP 10
#define DASH_RAM_CHART_WIDTH (1280 - 2 * DASH_RAM_MARGIN)
#define DASH_RAM_CHART_COUNT 3
#define DASH_RAM_CHART_HEIGHT ((800 - Y_ORIGIN - DASH_RAM_MARGIN - (DASH_RAM_CHART_COUNT - 1) * DASH_RAM_CHART_GAP) / DASH_RAM_CHART_COUNT)
#define DASH_RAM_SCALE 1000
#define DASH_RAM_LEGEND_STEP 30
#define DASH_RAM_SERIES_MAX 3

typedef struct {
    int var_id;
    lv_color_t color;
} series_def_t;

typedef struct {
    lv_obj_t * chart;
    int count;
    lv_chart_series_t * series[DASH_RAM_SERIES_MAX];
    lv_obj_t * labels[DASH_RAM_SERIES_MAX];
    const series_def_t * defs;
} ram_chart_t;

/* lv_color_t is stored blue/green/red: use designated fields, not positional RGB. */
#define COLOR_WHITE {.red = 255, .green = 255, .blue = 255}
#define COLOR_GREEN {.red = 0, .green = 255, .blue = 0}
#define COLOR_RED {.red = 255, .green = 0, .blue = 0}
#define COLOR_ORANGE {.red = 255, .green = 140, .blue = 0}
#define COLOR_CYAN {.red = 0, .green = 255, .blue = 255}

static const series_def_t top_defs[] = {
    {RPM, COLOR_WHITE},
    {LOAD_CALC, COLOR_GREEN},
    {EQ_RAT11, COLOR_ORANGE},
};

static const series_def_t middle_defs[] = {
    {SPARKADV, COLOR_GREEN},
    {KNOCKR, COLOR_RED},
    {VCT_ACTUAL, COLOR_CYAN},
};

static const series_def_t bottom_defs[] = {
    {KS_THRESHOLD, COLOR_GREEN},
    {KS_MAG, COLOR_RED},
    {KS_MAG_EMA, COLOR_WHITE},
};

static ram_chart_t top_chart;
static ram_chart_t middle_chart;
static ram_chart_t bottom_chart;
static uint32_t last_sample_tick;
static bool sampling_started;

static void create_ram_chart(ram_chart_t * rc, lv_obj_t * screen, int y, const series_def_t * defs, int count)
{
    rc->defs = defs;
    rc->count = count;
    rc->chart = lv_chart_create(screen);
    lv_obj_set_pos(rc->chart, DASH_RAM_MARGIN, y);
    lv_obj_set_size(rc->chart, DASH_RAM_CHART_WIDTH, DASH_RAM_CHART_HEIGHT);
    lv_obj_remove_flag(rc->chart, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(rc->chart, lv_color_black(), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(rc->chart, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_border_width(rc->chart, 1, LV_PART_MAIN);
    lv_obj_set_style_border_color(rc->chart, lv_color_make(150, 150, 150), LV_PART_MAIN);
    lv_obj_set_style_radius(rc->chart, 0, LV_PART_MAIN);
    lv_obj_set_style_pad_all(rc->chart, 0, LV_PART_MAIN);
    lv_obj_set_style_line_color(rc->chart, lv_color_make(50, 50, 50), LV_PART_MAIN);
    lv_obj_set_style_line_width(rc->chart, 5, LV_PART_ITEMS);
    lv_obj_set_style_size(rc->chart, 0, 0, LV_PART_INDICATOR);
    lv_chart_set_type(rc->chart, LV_CHART_TYPE_LINE);
    lv_chart_set_point_count(rc->chart, DASH_RAM_POINT_COUNT);
    lv_chart_set_update_mode(rc->chart, LV_CHART_UPDATE_MODE_SHIFT);
    lv_chart_set_div_line_count(rc->chart, 5, 5);
    lv_chart_set_axis_range(rc->chart, LV_CHART_AXIS_PRIMARY_Y, 0, DASH_RAM_SCALE);

    for(int i = 0; i < count; i++) {
        rc->series[i] = lv_chart_add_series(rc->chart, defs[i].color, LV_CHART_AXIS_PRIMARY_Y);
        lv_chart_set_all_value(rc->chart, rc->series[i], LV_CHART_POINT_NONE);

        rc->labels[i] = lv_label_create(rc->chart);
        lv_obj_set_pos(rc->labels[i], 10, 5 + i * DASH_RAM_LEGEND_STEP);
        lv_obj_set_style_text_font(rc->labels[i], &consolas_25, LV_PART_MAIN);
        lv_obj_set_style_text_color(rc->labels[i], defs[i].color, LV_PART_MAIN);
    }
}

static void push_ram_chart(ram_chart_t * rc)
{
    for(int i = 0; i < rc->count; i++) {
        const _vars * variable = get_var(rc->defs[i].var_id);
        double normalized = (variable->value - variable->min) / (variable->max - variable->min) * DASH_RAM_SCALE;
        lv_chart_set_next_value(rc->chart, rc->series[i], (lv_value_precise_t)LV_CLAMP(0.0, normalized, (double)DASH_RAM_SCALE));
    }
}

static void update_ram_chart_labels(ram_chart_t * rc)
{
    for(int i = 0; i < rc->count; i++) {
        const _vars * variable = get_var(rc->defs[i].var_id);
        lv_label_set_text_fmt(rc->labels[i], "%s %s%s", variable->name, variable->str, variable->unit);
    }
}

void create_dash_ram(lv_obj_t * screen)
{
    lv_obj_set_user_data(screen, "dash_ram");
    lv_obj_set_style_bg_color(screen, lv_color_black(), LV_PART_MAIN);
    lv_obj_remove_flag(screen, LV_OBJ_FLAG_SCROLLABLE);
    create_ram_chart(&top_chart, screen, Y_ORIGIN, top_defs, sizeof(top_defs) / sizeof(top_defs[0]));
    create_ram_chart(&middle_chart, screen, Y_ORIGIN + DASH_RAM_CHART_HEIGHT + DASH_RAM_CHART_GAP, middle_defs, sizeof(middle_defs) / sizeof(middle_defs[0]));
    create_ram_chart(&bottom_chart, screen, Y_ORIGIN + 2 * (DASH_RAM_CHART_HEIGHT + DASH_RAM_CHART_GAP), bottom_defs, sizeof(bottom_defs) / sizeof(bottom_defs[0]));
}

void update_dash_ram(void)
{
    uint32_t now = lv_tick_get();

    if(!sampling_started || lv_tick_elaps(last_sample_tick) > DASH_RAM_WINDOW_MS) {
        last_sample_tick = now;
        sampling_started = true;
    }

    while((now - last_sample_tick) >= DASH_RAM_SAMPLE_MS) {
        push_ram_chart(&top_chart);
        push_ram_chart(&middle_chart);
        push_ram_chart(&bottom_chart);
        last_sample_tick += DASH_RAM_SAMPLE_MS;
    }

    update_ram_chart_labels(&top_chart);
    update_ram_chart_labels(&middle_chart);
    update_ram_chart_labels(&bottom_chart);
}
