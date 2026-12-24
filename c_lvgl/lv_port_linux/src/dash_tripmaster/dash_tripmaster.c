#include "dash_tripmaster.h"
#include "tripmaster.h"
#include "vars.h"
#include <stdio.h>
#include <string.h>
#include <time.h>

LV_FONT_DECLARE(consolas_25)
LV_FONT_DECLARE(consolas_35)
LV_FONT_DECLARE(consolas_40)
LV_FONT_DECLARE(consolas_50)

#define TRIP_PANEL_WIDTH 620
#define TRIP_PANEL_HEIGHT 610
#define TRIP_PANEL_Y (Y_ORIGIN + 70)
#define TRIP_PANEL_MARGIN 10
#define TRIP_ROW_Y 120
#define TRIP_ROW_STEP 70
#define TRIP_MIN_AVERAGE_S 5.0

enum {ROW_MOVING, ROW_TOTAL, ROW_AVG_MOVING, ROW_AVG_TOTAL, ROW_MAX, ROW_COUNT};

typedef struct {
    lv_obj_t * distance;
    lv_obj_t * rows[ROW_COUNT];
} trip_view_t;

static const char * const row_captions[ROW_COUNT] = {"ROULAGE", "TOTAL", "MOY ROUL", "MOY TOT", "VMAX"};
static trip_view_t views[TRIP_COUNT];
static lv_obj_t * speed_label;

static void set_text(lv_obj_t * label, const char * text)
{
    if(strcmp(lv_label_get_text(label), text) != 0) lv_label_set_text(label, text);
}

static lv_obj_t * create_label(lv_obj_t * parent, const char * text, const lv_font_t * font, lv_color_t color)
{
    lv_obj_t * label = lv_label_create(parent);
    lv_label_set_text(label, text);
    lv_obj_set_style_text_font(label, font, LV_PART_MAIN);
    lv_obj_set_style_text_color(label, color, LV_PART_MAIN);
    return label;
}

static void reset_cb(lv_event_t * e)
{
    trip_id_t id = (trip_id_t)(intptr_t)lv_event_get_user_data(e);
    tripmaster_reset(id);
    update_dash_tripmaster();
}

static void create_trip_view(lv_obj_t * screen, trip_id_t id, int x, const char * title, const char * reset_text)
{
    const lv_color_t yellow = lv_color_make(200, 200, 0);
    const lv_color_t blue = lv_color_make(63, 154, 218);

    lv_obj_t * panel = lv_obj_create(screen);
    lv_obj_set_size(panel, TRIP_PANEL_WIDTH, TRIP_PANEL_HEIGHT);
    lv_obj_set_pos(panel, x, TRIP_PANEL_Y);
    lv_obj_set_style_bg_color(panel, lv_color_make(25, 30, 36), LV_PART_MAIN);
    lv_obj_set_style_border_width(panel, 1, LV_PART_MAIN);
    lv_obj_set_style_border_color(panel, lv_color_make(120, 130, 140), LV_PART_MAIN);
    lv_obj_set_style_pad_all(panel, 0, LV_PART_MAIN);
    lv_obj_remove_flag(panel, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t * title_label = create_label(panel, title, &consolas_35, yellow);
    lv_obj_align(title_label, LV_ALIGN_TOP_LEFT, 15, 8);

    views[id].distance = create_label(panel, "0.00", &consolas_50, lv_color_white());
    lv_obj_align(views[id].distance, LV_ALIGN_TOP_RIGHT, -75, 45);
    lv_obj_t * distance_unit = create_label(panel, "km", &consolas_35, blue);
    lv_obj_align(distance_unit, LV_ALIGN_TOP_RIGHT, -15, 55);

    for(int row = 0; row < ROW_COUNT; row++) {
        int y = TRIP_ROW_Y + row * TRIP_ROW_STEP;
        lv_obj_t * caption = create_label(panel, row_captions[row], &consolas_25, yellow);
        lv_obj_align(caption, LV_ALIGN_TOP_LEFT, 15, y + 10);
        views[id].rows[row] = create_label(panel, "-", &consolas_40, lv_color_white());
        lv_obj_align(views[id].rows[row], LV_ALIGN_TOP_RIGHT, -15, y);
    }

    lv_obj_t * reset = lv_button_create(panel);
    lv_obj_set_size(reset, TRIP_PANEL_WIDTH - 30, 90);
    lv_obj_align(reset, LV_ALIGN_BOTTOM_MID, 0, -10);
    lv_obj_add_event_cb(reset, reset_cb, LV_EVENT_LONG_PRESSED, (void *)(intptr_t)id);
    lv_obj_t * reset_label = create_label(reset, reset_text, &consolas_25, lv_color_white());
    lv_obj_center(reset_label);
}

static void format_time(char * out, size_t size, double seconds)
{
    int total = (int)seconds;
    snprintf(out, size, "%d:%02d:%02d", total / 3600, total / 60 % 60, total % 60);
}

static void format_average(char * out, size_t size, double distance_km, double seconds)
{
    if(seconds < TRIP_MIN_AVERAGE_S) snprintf(out, size, "- km/h");
    else snprintf(out, size, "%.1f km/h", distance_km * 3600.0 / seconds);
}

static void update_trip_view(trip_id_t id)
{
    const trip_t * trip = tripmaster_get(id);
    char text[24];

    snprintf(text, sizeof(text), "%.2f", trip->distance_km);
    set_text(views[id].distance, text);
    format_time(text, sizeof(text), trip->moving_s);
    set_text(views[id].rows[ROW_MOVING], text);
    format_time(text, sizeof(text), trip->total_s);
    set_text(views[id].rows[ROW_TOTAL], text);
    format_average(text, sizeof(text), trip->distance_km, trip->moving_s);
    set_text(views[id].rows[ROW_AVG_MOVING], text);
    format_average(text, sizeof(text), trip->distance_km, trip->total_s);
    set_text(views[id].rows[ROW_AVG_TOTAL], text);
    snprintf(text, sizeof(text), "%.0f km/h", trip->max_kmh);
    set_text(views[id].rows[ROW_MAX], text);
}

void create_dash_tripmaster(lv_obj_t * screen)
{
    lv_obj_set_user_data(screen, "dash_tripmaster");
    lv_obj_set_style_bg_color(screen, lv_color_make(10, 12, 15), LV_PART_MAIN);

    speed_label = create_label(screen, "- km/h", &consolas_50, lv_color_white());
    lv_obj_align(speed_label, LV_ALIGN_TOP_MID, 0, Y_ORIGIN + 5);

    create_trip_view(screen, TRIP_A, TRIP_PANEL_MARGIN, "TRIP A", "RESET A (appui long)");
    create_trip_view(screen, TRIP_B, 1280 - TRIP_PANEL_MARGIN - TRIP_PANEL_WIDTH, "TRIP B", "RESET B (appui long)");

    tripmaster_init(NULL);
    update_dash_tripmaster();
}

void poll_dash_tripmaster(void)
{
    struct timespec now;
    clock_gettime(CLOCK_MONOTONIC, &now);
    uint64_t now_ms = (uint64_t)now.tv_sec * 1000 + (uint64_t)now.tv_nsec / 1000000;

    const _vars * odo = get_var(ODO);
    const _vars * vss = get_var(VSS);
    tripmaster_step(now_ms, odo->refreshed > 0, odo->value, vss->refreshed > 0, vss->value);

    const _vars * cc = get_var(CC);
    static bool cancel_pressed;
    bool cancel = cc->refreshed > 0 && (int)cc->value == CC_CANCEL;
    if(cancel && !cancel_pressed) tripmaster_reset(TRIP_B);
    cancel_pressed = cancel;
}

void update_dash_tripmaster(void)
{
    const _vars * vss = get_var(VSS);
    char text[24];

    if(vss->refreshed > 0) snprintf(text, sizeof(text), "%.0f km/h", vss->value);
    else snprintf(text, sizeof(text), "- km/h");
    set_text(speed_label, text);

    for(int id = 0; id < TRIP_COUNT; id++) update_trip_view((trip_id_t)id);
}
