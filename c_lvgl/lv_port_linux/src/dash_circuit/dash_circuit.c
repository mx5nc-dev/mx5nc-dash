#include "dash_circuit.h"
#include "circuit.h"
#include "thread_gps.h"
#include "vars.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

LV_FONT_DECLARE(consolas_25)
LV_FONT_DECLARE(consolas_35)
LV_FONT_DECLARE(consolas_50)

#define PANEL_X 10
#define PANEL_Y Y_ORIGIN
#define PANEL_W 730
#define PANEL_H 690
#define TRACE_SIZE 500
#define TRACE_X 750
#define TRACE_Y (Y_ORIGIN + 70)
#define TRACE_MARGIN 25
#define TRACE_MIN_SPAN_M 50.0
#define DOT_SIZE 20
#define TIMER_SCALE 640 /* 256 = 100%: the 50 px font is enlarged to read the timer at a glance */
#define TIMER_Y 75
#define TIMER_H 150
#define ROWS_Y 235
#define ROW_STEP 56
#define BUTTONS_Y 590
#define BUTTON_H 95

enum {ROW_LAP, ROW_DELTA_PREV, ROW_DELTA_BEST, ROW_LAST, ROW_BEST, ROW_COUNT};

static lv_obj_t * menu_panel;
static lv_obj_t * menu_selection;
static lv_obj_t * menu_position;
static lv_obj_t * menu_info;
static lv_obj_t * menu_message_label;
static lv_obj_t * button_validate;
static lv_obj_t * button_new_circuit;
static lv_obj_t * button_new_route;

static lv_obj_t * run_panel;
static lv_obj_t * run_title;
static lv_obj_t * run_state;
static lv_obj_t * run_gps;
static lv_obj_t * timer_label;
static lv_obj_t * row_caption[ROW_COUNT];
static lv_obj_t * row_value[ROW_COUNT];
static lv_obj_t * last_deltas_label;
static lv_obj_t * run_message;
static lv_obj_t * button_save;

static lv_obj_t * ref_line;
static lv_obj_t * trace_line;
static lv_obj_t * position_dot;
static lv_point_precise_t ref_line_points[CIRCUIT_MAX_POINTS];
static lv_point_precise_t trace_line_points[CIRCUIT_MAX_POINTS];

static int menu_index;
static const char * menu_message = "";
static unsigned drawn_version = ~0u;

static lv_color_t yellow(void)
{
    return lv_color_make(200, 200, 0);
}

static bool set_text(lv_obj_t * label, const char * text)
{
    if(strcmp(lv_label_get_text(label), text) == 0) return false;
    lv_label_set_text(label, text);
    return true;
}

static void set_hidden(lv_obj_t * obj, bool hidden)
{
    if(lv_obj_has_flag(obj, LV_OBJ_FLAG_HIDDEN) == hidden) return;
    if(hidden) lv_obj_add_flag(obj, LV_OBJ_FLAG_HIDDEN);
    else lv_obj_remove_flag(obj, LV_OBJ_FLAG_HIDDEN);
}

static lv_obj_t * create_label(lv_obj_t * parent, const char * text, const lv_font_t * font, lv_color_t color)
{
    lv_obj_t * label = lv_label_create(parent);
    lv_label_set_text(label, text);
    lv_obj_set_style_text_font(label, font, LV_PART_MAIN);
    lv_obj_set_style_text_color(label, color, LV_PART_MAIN);
    return label;
}

static lv_obj_t * create_panel(lv_obj_t * parent)
{
    lv_obj_t * panel = lv_obj_create(parent);
    lv_obj_set_size(panel, PANEL_W, PANEL_H);
    lv_obj_set_pos(panel, PANEL_X, PANEL_Y);
    lv_obj_set_style_bg_opa(panel, LV_OPA_TRANSP, LV_PART_MAIN);
    lv_obj_set_style_border_width(panel, 0, LV_PART_MAIN);
    lv_obj_set_style_pad_all(panel, 0, LV_PART_MAIN);
    lv_obj_remove_flag(panel, LV_OBJ_FLAG_SCROLLABLE);
    return panel;
}

static lv_obj_t * create_button(lv_obj_t * parent, const char * text, int x, int y, int width, lv_event_cb_t callback)
{
    lv_obj_t * button = lv_button_create(parent);
    lv_obj_set_size(button, width, BUTTON_H);
    lv_obj_set_pos(button, x, y);
    lv_obj_add_event_cb(button, callback, LV_EVENT_CLICKED, NULL);
    lv_obj_t * label = create_label(button, text, &consolas_35, lv_color_white());
    lv_obj_center(label);
    return button;
}

/* ---------- selection handling ---------- */

static void select_index(int index)
{
    int count = circuit_count();
    if(index < 0 || index > count) index = count;
    menu_index = index;
    if(index < count) circuit_select(index);
    else circuit_deselect();
}

static void select_saved(track_kind_t kind, int number)
{
    track_info_t info;
    for(int i = 0; i < circuit_count(); i++) {
        if(circuit_info(i, &info) && info.kind == kind && info.number == number) {
            select_index(i);
            return;
        }
    }
    select_index(circuit_count());
}

static void previous_cb(lv_event_t * e)
{
    LV_UNUSED(e);
    int entries = circuit_count() + 1;
    menu_message = "";
    select_index((menu_index + entries - 1) % entries);
}

static void next_cb(lv_event_t * e)
{
    LV_UNUSED(e);
    menu_message = "";
    select_index((menu_index + 1) % (circuit_count() + 1));
}

static void validate_cb(lv_event_t * e)
{
    LV_UNUSED(e);
    menu_message = "";
    circuit_start();
}

static void new_circuit_cb(lv_event_t * e)
{
    LV_UNUSED(e);
    menu_message = "";
    circuit_new(TRACK_CIRCUIT);
}

static void new_route_cb(lv_event_t * e)
{
    LV_UNUSED(e);
    menu_message = "";
    circuit_new(TRACK_ROUTE);
}

static void back_cb(lv_event_t * e)
{
    LV_UNUSED(e);
    circuit_status_t status;
    circuit_get_status(&status);
    bool recording = status.state == CIRCUIT_REC_CIRCUIT || status.state == CIRCUIT_REC_ROUTE;
    circuit_stop();
    if(recording) select_index(circuit_count());
    else select_saved(status.kind, status.number);
}

static void save_cb(lv_event_t * e)
{
    LV_UNUSED(e);
    circuit_msg_t result = circuit_finish_route();
    circuit_status_t status;
    circuit_get_status(&status);
    if(result == CIRCUIT_MSG_ROUTE_SAVED) {
        menu_message = "TRAJET ENREGISTRE";
        select_saved(status.kind, status.number);
    }
    else {
        menu_message = "TRAJET TROP COURT";
        select_index(circuit_count());
    }
}

/* ---------- creation ---------- */

static void create_menu(lv_obj_t * screen)
{
    menu_panel = create_panel(screen);
    lv_obj_t * title = create_label(menu_panel, "CIRCUITS / TRAJETS", &consolas_35, yellow());
    lv_obj_align(title, LV_ALIGN_TOP_LEFT, 10, 5);

    menu_selection = create_label(menu_panel, "-", &consolas_50, lv_color_white());
    lv_obj_align(menu_selection, LV_ALIGN_TOP_LEFT, 10, 90);
    menu_position = create_label(menu_panel, "", &consolas_35, lv_color_make(63, 154, 218));
    lv_obj_align(menu_position, LV_ALIGN_TOP_RIGHT, -10, 100);
    menu_info = create_label(menu_panel, "", &consolas_50, lv_color_white());
    lv_obj_align(menu_info, LV_ALIGN_TOP_LEFT, 10, 190);
    menu_message_label = create_label(menu_panel, "", &consolas_35, lv_color_make(0, 230, 0));
    lv_obj_align(menu_message_label, LV_ALIGN_TOP_LEFT, 10, 300);

    create_button(menu_panel, "<", 10, BUTTONS_Y, 140, previous_cb);
    create_button(menu_panel, ">", PANEL_W - 10 - 140, BUTTONS_Y, 140, next_cb);
    button_validate = create_button(menu_panel, "VALIDER", 170, BUTTONS_Y, PANEL_W - 340, validate_cb);
    button_new_circuit = create_button(menu_panel, "CIRCUIT", 170, BUTTONS_Y, (PANEL_W - 340 - 10) / 2, new_circuit_cb);
    button_new_route = create_button(menu_panel, "TRAJET", 170 + (PANEL_W - 340 - 10) / 2 + 10, BUTTONS_Y, (PANEL_W - 340 - 10) / 2, new_route_cb);
}

static void create_row(int row, const char * caption)
{
    int y = ROWS_Y + row * ROW_STEP;
    row_caption[row] = create_label(run_panel, caption, &consolas_25, yellow());
    lv_obj_align(row_caption[row], LV_ALIGN_TOP_LEFT, 10, y + 14);
    row_value[row] = create_label(run_panel, "--", &consolas_50, lv_color_white());
    lv_obj_align(row_value[row], LV_ALIGN_TOP_RIGHT, -10, y);
}

static void create_run(lv_obj_t * screen)
{
    run_panel = create_panel(screen);
    run_title = create_label(run_panel, "", &consolas_35, yellow());
    lv_obj_align(run_title, LV_ALIGN_TOP_LEFT, 10, 5);
    run_gps = create_label(run_panel, "", &consolas_25, lv_color_make(63, 154, 218));
    lv_obj_align(run_gps, LV_ALIGN_TOP_RIGHT, -10, 12);
    run_state = create_label(run_panel, "", &consolas_25, lv_color_white());
    lv_obj_align(run_state, LV_ALIGN_TOP_LEFT, 10, 48);

    lv_obj_t * timer_box = lv_obj_create(run_panel);
    lv_obj_set_size(timer_box, PANEL_W, TIMER_H);
    lv_obj_set_pos(timer_box, 0, TIMER_Y);
    lv_obj_set_style_bg_opa(timer_box, LV_OPA_TRANSP, LV_PART_MAIN);
    lv_obj_set_style_border_width(timer_box, 0, LV_PART_MAIN);
    lv_obj_set_style_pad_all(timer_box, 0, LV_PART_MAIN);
    lv_obj_remove_flag(timer_box, LV_OBJ_FLAG_SCROLLABLE);
    timer_label = create_label(timer_box, "0:00.0", &consolas_50, lv_color_white());
    lv_obj_set_pos(timer_label, 10, 0);
    lv_obj_set_style_transform_pivot_x(timer_label, 0, LV_PART_MAIN);
    lv_obj_set_style_transform_pivot_y(timer_label, 0, LV_PART_MAIN);
    lv_obj_set_style_transform_scale_x(timer_label, TIMER_SCALE, LV_PART_MAIN);
    lv_obj_set_style_transform_scale_y(timer_label, TIMER_SCALE, LV_PART_MAIN);

    create_row(ROW_LAP, "TOUR");
    create_row(ROW_DELTA_PREV, "VS PRECEDENT");
    create_row(ROW_DELTA_BEST, "VS MEILLEUR");
    create_row(ROW_LAST, "DERNIER");
    create_row(ROW_BEST, "MEILLEUR");
    last_deltas_label = create_label(run_panel, "", &consolas_25, lv_color_white());
    lv_obj_align(last_deltas_label, LV_ALIGN_TOP_RIGHT, -220, ROWS_Y + ROW_LAST * ROW_STEP + 14);

    run_message = create_label(run_panel, "", &consolas_35, lv_color_make(0, 230, 0));
    lv_obj_align(run_message, LV_ALIGN_TOP_LEFT, 10, ROWS_Y + ROW_COUNT * ROW_STEP + 5);

    create_button(run_panel, "RETOUR", 10, BUTTONS_Y, 200, back_cb);
    button_save = create_button(run_panel, "ENREGISTRER", 230, BUTTONS_Y, 330, save_cb);
}

static void create_trace(lv_obj_t * screen)
{
    lv_obj_t * box = lv_obj_create(screen);
    lv_obj_set_size(box, TRACE_SIZE, TRACE_SIZE);
    lv_obj_set_pos(box, TRACE_X, TRACE_Y);
    lv_obj_set_style_bg_color(box, lv_color_make(25, 30, 36), LV_PART_MAIN);
    lv_obj_set_style_border_width(box, 0, LV_PART_MAIN);
    lv_obj_set_style_pad_all(box, 0, LV_PART_MAIN);
    lv_obj_remove_flag(box, LV_OBJ_FLAG_SCROLLABLE);

    ref_line = lv_line_create(box);
    lv_obj_set_style_line_width(ref_line, 4, LV_PART_MAIN);
    lv_obj_set_style_line_color(ref_line, lv_color_make(110, 120, 130), LV_PART_MAIN);
    lv_obj_set_style_line_rounded(ref_line, true, LV_PART_MAIN);
    lv_obj_add_flag(ref_line, LV_OBJ_FLAG_HIDDEN);

    trace_line = lv_line_create(box);
    lv_obj_set_style_line_width(trace_line, 4, LV_PART_MAIN);
    lv_obj_set_style_line_color(trace_line, lv_color_make(0, 200, 0), LV_PART_MAIN);
    lv_obj_set_style_line_rounded(trace_line, true, LV_PART_MAIN);
    lv_obj_add_flag(trace_line, LV_OBJ_FLAG_HIDDEN);

    position_dot = lv_obj_create(box);
    lv_obj_set_size(position_dot, DOT_SIZE, DOT_SIZE);
    lv_obj_set_style_radius(position_dot, LV_RADIUS_CIRCLE, LV_PART_MAIN);
    lv_obj_set_style_bg_color(position_dot, lv_color_make(255, 0, 0), LV_PART_MAIN);
    lv_obj_set_style_border_width(position_dot, 0, LV_PART_MAIN);
    lv_obj_remove_flag(position_dot, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(position_dot, LV_OBJ_FLAG_HIDDEN);
}

void create_dash_circuit(lv_obj_t * screen)
{
    lv_obj_set_user_data(screen, "dash_circuit");
    lv_obj_set_style_bg_color(screen, lv_color_make(10, 12, 15), LV_PART_MAIN);

    circuit_init(NULL);
    create_trace(screen);
    create_menu(screen);
    create_run(screen);
    select_index(0);
    update_dash_circuit();
}

/* ---------- live data ---------- */

void poll_dash_circuit(void)
{
    static unsigned last_seq;
    gps_info_t gps;
    gps_get_info(&gps);
    if(!gps.has_position || gps.fix_seq == last_seq) return;

    last_seq = gps.fix_seq;
    circuit_fix_t fix = {gps.latitude, gps.longitude, gps.fix_time_s, gps.fix_mono_s};
    circuit_feed(&fix);
}

/* ---------- display ---------- */

static void update_trace(void)
{
    unsigned version = circuit_version();
    if(version == drawn_version) return;
    drawn_version = version;

    int ref_count;
    int trace_count;
    const track_point_t * ref = circuit_reference(&ref_count);
    const track_point_t * trace = circuit_trace(&trace_count);

    double min_x = INFINITY, max_x = -INFINITY, min_y = INFINITY, max_y = -INFINITY;
    for(int i = 0; i < ref_count; i++) {
        min_x = fmin(min_x, ref[i].x);
        max_x = fmax(max_x, ref[i].x);
        min_y = fmin(min_y, ref[i].y);
        max_y = fmax(max_y, ref[i].y);
    }
    for(int i = 0; i < trace_count; i++) {
        min_x = fmin(min_x, trace[i].x);
        max_x = fmax(max_x, trace[i].x);
        min_y = fmin(min_y, trace[i].y);
        max_y = fmax(max_y, trace[i].y);
    }

    double x, y;
    bool has_position = circuit_position(&x, &y);
    if(ref_count + trace_count == 0) {
        if(!has_position) {
            set_hidden(ref_line, true);
            set_hidden(trace_line, true);
            set_hidden(position_dot, true);
            return;
        }
        min_x = max_x = x;
        min_y = max_y = y;
    }

    double span = fmax(fmax(max_x - min_x, max_y - min_y), TRACE_MIN_SPAN_M);
    double scale = (TRACE_SIZE - 2.0 * TRACE_MARGIN) / span;
    double center_x = (min_x + max_x) / 2.0;
    double center_y = (min_y + max_y) / 2.0;

    for(int i = 0; i < ref_count; i++) {
        ref_line_points[i].x = (float)(TRACE_SIZE / 2.0 + (ref[i].x - center_x) * scale);
        ref_line_points[i].y = (float)(TRACE_SIZE / 2.0 - (ref[i].y - center_y) * scale);
    }
    for(int i = 0; i < trace_count; i++) {
        trace_line_points[i].x = (float)(TRACE_SIZE / 2.0 + (trace[i].x - center_x) * scale);
        trace_line_points[i].y = (float)(TRACE_SIZE / 2.0 - (trace[i].y - center_y) * scale);
    }
    lv_line_set_points(ref_line, ref_line_points, (uint32_t)ref_count);
    lv_line_set_points(trace_line, trace_line_points, (uint32_t)trace_count);
    set_hidden(ref_line, ref_count < 2);
    set_hidden(trace_line, trace_count < 2);

    double dot_x = TRACE_SIZE / 2.0 + (x - center_x) * scale;
    double dot_y = TRACE_SIZE / 2.0 - (y - center_y) * scale;
    bool visible = has_position && dot_x >= 0 && dot_x < TRACE_SIZE && dot_y >= 0 && dot_y < TRACE_SIZE;
    if(visible) lv_obj_set_pos(position_dot, (int)(dot_x - DOT_SIZE / 2.0), (int)(dot_y - DOT_SIZE / 2.0));
    set_hidden(position_dot, !visible);
}

static void update_menu(void)
{
    char text[48];
    track_info_t info;
    int count = circuit_count();
    bool saved = menu_index < count && circuit_info(menu_index, &info);

    if(saved) {
        snprintf(text, sizeof(text), "%s %d", info.kind == TRACK_ROUTE ? "TRAJET" : "CIRCUIT", info.number);
        set_text(menu_selection, text);
        snprintf(text, sizeof(text), "%d / %d", menu_index + 1, count);
        set_text(menu_position, text);
        if(info.has_best) {
            char best[16];
            circuit_format_time(best, sizeof(best), info.best_s);
            snprintf(text, sizeof(text), "MEILLEUR %s", best);
        }
        else snprintf(text, sizeof(text), "AUCUN TEMPS");
        set_text(menu_info, text);
    }
    else {
        set_text(menu_selection, "NOUVEAU");
        set_text(menu_position, "");
        set_text(menu_info, "CHOISIR LE TYPE");
    }
    set_hidden(button_validate, !saved);
    set_hidden(button_new_circuit, saved);
    set_hidden(button_new_route, saved);
    set_text(menu_message_label, menu_message);
}

static void set_delta(lv_obj_t * label, bool valid, double delta)
{
    char text[16] = "--";
    double rounded = valid ? round(delta * 10.0) / 10.0 : 0.0;
    if(valid) snprintf(text, sizeof(text), "%+.1f", rounded);
    if(!set_text(label, text)) return;

    lv_color_t color = lv_color_white();
    if(valid && rounded < 0.0) color = lv_color_make(0, 230, 0);
    else if(valid && rounded > 0.0) color = lv_color_make(255, 60, 60);
    lv_obj_set_style_text_color(label, color, LV_PART_MAIN);
}

static void set_time(lv_obj_t * label, bool valid, double seconds)
{
    char text[16] = "--";
    if(valid) circuit_format_time(text, sizeof(text), seconds);
    set_text(label, text);
}

static const char * state_text(const circuit_status_t * status)
{
    switch(status->state) {
        case CIRCUIT_ARMED: return "ATTENTE LIGNE DE DEPART";
        case CIRCUIT_RUNNING: return status->kind == TRACK_ROUTE ? "TRAJET EN COURS" : "TOUR EN COURS";
        case CIRCUIT_REC_CIRCUIT: return "ENREGISTREMENT : BOUCLEZ LE CIRCUIT";
        case CIRCUIT_REC_ROUTE: return "ENREGISTREMENT DU TRAJET";
        case CIRCUIT_IDLE: break;
    }
    return "";
}

static const char * message_text(circuit_msg_t message)
{
    switch(message) {
        case CIRCUIT_MSG_CIRCUIT_SAVED: return "CIRCUIT ENREGISTRE";
        case CIRCUIT_MSG_ROUTE_RECORDED: return "TEMPS ENREGISTRE";
        case CIRCUIT_MSG_ROUTE_REJECTED: return "TRACE NON CONFORME";
        case CIRCUIT_MSG_ROUTE_SAVED:
        case CIRCUIT_MSG_ROUTE_TOO_SHORT:
        case CIRCUIT_MSG_NONE: break;
    }
    return "";
}

static void update_run(const circuit_status_t * status)
{
    char text[48];
    bool route = status->kind == TRACK_ROUTE;
    bool recording = status->state == CIRCUIT_REC_CIRCUIT || status->state == CIRCUIT_REC_ROUTE;

    if(recording) snprintf(text, sizeof(text), "NOUVEAU %s", route ? "TRAJET" : "CIRCUIT");
    else snprintf(text, sizeof(text), "%s %d", route ? "TRAJET" : "CIRCUIT", status->number);
    set_text(run_title, text);
    set_text(run_state, state_text(status));
    set_hidden(button_save, status->state != CIRCUIT_REC_ROUTE);

    gps_info_t gps;
    gps_get_info(&gps);
    if(gps.has_position) snprintf(text, sizeof(text), "GPS %d SAT", gps.satellites);
    else snprintf(text, sizeof(text), "PAS DE FIX GPS");
    set_text(run_gps, text);

    struct timespec now;
    clock_gettime(CLOCK_MONOTONIC, &now);
    circuit_format_time(text, sizeof(text), circuit_elapsed_s(now.tv_sec + now.tv_nsec / 1e9));
    set_text(timer_label, text);

    set_text(row_caption[ROW_LAP], route ? "FAITS" : "TOUR");
    snprintf(text, sizeof(text), "%d", route ? status->laps_done : status->lap);
    set_text(row_value[ROW_LAP], text);
    set_delta(row_value[ROW_DELTA_PREV], status->has_delta_prev, status->delta_prev_s);
    set_delta(row_value[ROW_DELTA_BEST], status->has_delta_best, status->delta_best_s);
    set_time(row_value[ROW_LAST], status->has_last, status->last_s);
    set_time(row_value[ROW_BEST], status->has_best, status->best_s);

    text[0] = '\0';
    if(status->has_last_delta_prev) snprintf(text, sizeof(text), "PREC %+.1f", status->last_delta_prev_s);
    if(status->has_last_delta_best) {
        size_t used = strlen(text);
        snprintf(text + used, sizeof(text) - used, "%sMEIL %+.1f", used > 0 ? "  " : "", status->last_delta_best_s);
    }
    set_text(last_deltas_label, text);
    set_text(run_message, message_text(status->msg));
}

void update_dash_circuit(void)
{
    circuit_status_t status;
    circuit_get_status(&status);

    bool menu = status.state == CIRCUIT_IDLE;
    set_hidden(menu_panel, !menu);
    set_hidden(run_panel, menu);
    if(menu) update_menu();
    else update_run(&status);
    update_trace();
}
