#include "dash_dtc.h"
#include "thread_dtc.h"
#include "vars.h"

#include <stdio.h>
#include <string.h>

LV_FONT_DECLARE(consolas_35)

#define DASH_DTC_MARGIN 20
#define DASH_DTC_BUTTON_WIDTH 380
#define DASH_DTC_BUTTON_HEIGHT 140
#define DASH_DTC_BUTTON_GAP 30
#define DASH_DTC_TOP (Y_ORIGIN + 20)
#define DASH_DTC_LIST_X (DASH_DTC_MARGIN + DASH_DTC_BUTTON_WIDTH + 30)
#define DASH_DTC_LIST_WIDTH (1280 - DASH_DTC_LIST_X - DASH_DTC_MARGIN)
#define DASH_DTC_LIST_HEIGHT 560
#define DASH_DTC_COLUMNS 2

static lv_obj_t * scan_button;
static lv_obj_t * clear_button;
static lv_obj_t * status_label;
static lv_obj_t * list_label;
static char last_status[DTC_MESSAGE_LEN + 32];
static char last_list[DTC_MAX_COUNT * 8 + 64];
static bool last_busy;

static void scan_clicked_cb(lv_event_t * e)
{
    LV_UNUSED(e);
    dtc_request_scan();
}

static void clear_clicked_cb(lv_event_t * e)
{
    LV_UNUSED(e);
    dtc_request_clear();
}

static lv_obj_t * create_button(lv_obj_t * screen, int y, const char * text, lv_color_t color, lv_event_cb_t callback)
{
    lv_obj_t * button = lv_button_create(screen);
    lv_obj_set_pos(button, DASH_DTC_MARGIN, y);
    lv_obj_set_size(button, DASH_DTC_BUTTON_WIDTH, DASH_DTC_BUTTON_HEIGHT);
    lv_obj_set_style_bg_color(button, color, LV_PART_MAIN);
    lv_obj_set_style_bg_color(button, lv_color_make(60, 60, 60), LV_PART_MAIN | LV_STATE_DISABLED);
    lv_obj_add_event_cb(button, callback, LV_EVENT_CLICKED, NULL);

    lv_obj_t * label = lv_label_create(button);
    lv_label_set_text(label, text);
    lv_obj_center(label);
    lv_obj_set_style_text_font(label, &consolas_35, LV_PART_MAIN);
    lv_obj_set_style_text_color(label, lv_color_white(), LV_PART_MAIN);
    return button;
}

static void set_text_if_changed(lv_obj_t * label, char * cache, size_t cache_size, const char * text)
{
    if(strcmp(cache, text) == 0) return;
    snprintf(cache, cache_size, "%s", text);
    lv_label_set_text(label, text);
}

void create_dash_dtc(lv_obj_t * screen)
{
    lv_obj_set_user_data(screen, "dash_dtc");
    lv_obj_set_style_bg_color(screen, lv_color_black(), LV_PART_MAIN);
    lv_obj_remove_flag(screen, LV_OBJ_FLAG_SCROLLABLE);

    scan_button = create_button(screen, DASH_DTC_TOP, "SCAN DTC", lv_color_make(0, 120, 60), scan_clicked_cb);
    clear_button = create_button(screen, DASH_DTC_TOP + DASH_DTC_BUTTON_HEIGHT + DASH_DTC_BUTTON_GAP, "CLEAR DTC", lv_color_make(180, 40, 20), clear_clicked_cb);

    status_label = lv_label_create(screen);
    lv_obj_set_pos(status_label, DASH_DTC_MARGIN, DASH_DTC_TOP + 2 * (DASH_DTC_BUTTON_HEIGHT + DASH_DTC_BUTTON_GAP));
    lv_obj_set_width(status_label, DASH_DTC_BUTTON_WIDTH);
    lv_label_set_long_mode(status_label, LV_LABEL_LONG_MODE_WRAP);
    lv_obj_set_style_text_font(status_label, &consolas_35, LV_PART_MAIN);
    lv_obj_set_style_text_color(status_label, lv_color_white(), LV_PART_MAIN);
    lv_label_set_text(status_label, "");

    lv_obj_t * panel = lv_obj_create(screen);
    lv_obj_set_pos(panel, DASH_DTC_LIST_X, DASH_DTC_TOP);
    lv_obj_set_size(panel, DASH_DTC_LIST_WIDTH, DASH_DTC_LIST_HEIGHT);
    lv_obj_remove_flag(panel, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_opa(panel, LV_OPA_TRANSP, LV_PART_MAIN);
    lv_obj_set_style_border_width(panel, 1, LV_PART_MAIN);
    lv_obj_set_style_border_color(panel, lv_color_make(150, 150, 150), LV_PART_MAIN);
    lv_obj_set_style_radius(panel, 0, LV_PART_MAIN);
    lv_obj_set_style_pad_all(panel, 20, LV_PART_MAIN);

    list_label = lv_label_create(panel);
    lv_obj_set_width(list_label, LV_PCT(100));
    lv_label_set_long_mode(list_label, LV_LABEL_LONG_MODE_WRAP);
    lv_obj_set_style_text_font(list_label, &consolas_35, LV_PART_MAIN);
    lv_obj_set_style_text_color(list_label, lv_color_make(255, 200, 0), LV_PART_MAIN);
    lv_obj_set_style_text_line_space(list_label, 10, LV_PART_MAIN);
    lv_label_set_text(list_label, "");
}

void update_dash_dtc(void)
{
    dtc_info_t info;
    char status[sizeof(last_status)];
    char list[sizeof(last_list)] = "";

    dtc_get_info(&info);

    switch(info.state) {
        case DTC_STATE_BUSY:
            snprintf(status, sizeof(status), "Waiting for ECU...");
            break;
        case DTC_STATE_SCAN_DONE:
            if(info.count == 0) snprintf(status, sizeof(status), "No DTC stored");
            else snprintf(status, sizeof(status), "%d DTC stored", info.count);
            break;
        case DTC_STATE_CLEAR_DONE:
            snprintf(status, sizeof(status), "DTC cleared");
            break;
        case DTC_STATE_ERROR:
            snprintf(status, sizeof(status), "Error: %s", info.message);
            break;
        default:
            snprintf(status, sizeof(status), "Press SCAN DTC");
            break;
    }

    for(int i = 0; i < info.count; i++) {
        size_t length = strlen(list);
        snprintf(list + length, sizeof(list) - length, "%s%s", info.codes[i], (i % DASH_DTC_COLUMNS == DASH_DTC_COLUMNS - 1) ? "\n" : "    ");
    }

    set_text_if_changed(status_label, last_status, sizeof(last_status), status);
    set_text_if_changed(list_label, last_list, sizeof(last_list), list);

    bool busy = info.state == DTC_STATE_BUSY;
    if(busy != last_busy) {
        lv_obj_set_state(scan_button, LV_STATE_DISABLED, busy);
        lv_obj_set_state(clear_button, LV_STATE_DISABLED, busy);
        last_busy = busy;
    }
}
