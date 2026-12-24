#include "fuel_trim_dial.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

LV_FONT_DECLARE(consolas_15)
LV_FONT_DECLARE(consolas_20)
LV_FONT_DECLARE(consolas_25)
LV_FONT_DECLARE(consolas_30)
LV_FONT_DECLARE(consolas_40)

#define DIAL_DIAMETER 250
#define DIAL_RADIUS (DIAL_DIAMETER / 2)
#define DIAL_WIDTH DIAL_DIAMETER
#define DIAL_HEIGHT DIAL_DIAMETER
#define DIAL_TOLERANCE 8.0
#define DIAL_RANGE 25.0
#define DIAL_STEP 5
#define DIAL_TICK_COUNT 11
#define DIAL_PIVOT_X (DIAL_RADIUS * 88 / 100)
#define DIAL_PIVOT_Y DIAL_RADIUS
#define DIAL_TEXT_X 14
#define DIAL_TEXT_WIDTH (DIAL_PIVOT_X - DIAL_TEXT_X - 6)
#define DIAL_TICK_INNER (DIAL_RADIUS * 52 / 100)
#define DIAL_TICK_OUTER (DIAL_RADIUS * 72 / 100)
#define DIAL_NEEDLE_LENGTH 60
#define DIAL_NEEDLE_OUTER DIAL_TICK_OUTER
#define DIAL_LABEL_RADIUS (DIAL_RADIUS * 88 / 100)

/* Screen angles: 0 deg points right, positive goes down; +25 is straight up. */
static const char * tick_texts[DIAL_TICK_COUNT] = {"-25", NULL, NULL, "-10", NULL, "0", NULL, "+10", NULL, NULL, "+25"};

static lv_point_precise_t tick_points[DIAL_TICK_COUNT][2];

static double value_to_angle(double value)
{
    return -LV_CLAMP(-DIAL_RANGE, value, DIAL_RANGE) * 90.0 / DIAL_RANGE;
}

static void polar(double angle_deg, double radius, lv_point_precise_t * point)
{
    double angle = angle_deg * M_PI / 180.0;
    point->x = DIAL_PIVOT_X + radius * cos(angle);
    point->y = DIAL_PIVOT_Y + radius * sin(angle);
}

static lv_obj_t * create_line(lv_obj_t * parent, lv_point_precise_t * points, int width, lv_color_t color)
{
    lv_obj_t * line = lv_line_create(parent);
    lv_line_set_points_mutable(line, points, 2);
    lv_obj_set_style_line_width(line, width, LV_PART_MAIN);
    lv_obj_set_style_line_color(line, color, LV_PART_MAIN);
    return line;
}

static lv_obj_t * create_label(lv_obj_t * parent, const char * text, const lv_font_t * font, lv_color_t color, int x, int y, int width, lv_text_align_t align)
{
    lv_obj_t * label = lv_label_create(parent);
    lv_label_set_text_static(label, text);
    lv_obj_set_pos(label, x, y);
    lv_obj_set_width(label, width);
    lv_obj_set_style_text_font(label, font, LV_PART_MAIN);
    lv_obj_set_style_text_align(label, align, LV_PART_MAIN);
    lv_obj_set_style_text_color(label, color, LV_PART_MAIN);
    return label;
}

void fuel_trim_dial_get_size(int * width, int * height)
{
    *width = DIAL_WIDTH;
    *height = DIAL_HEIGHT;
}

void fuel_trim_dial_create(fuel_trim_dial_t * widget, lv_obj_t * parent, int x, int y)
{
    lv_color_t white = lv_color_white();
    lv_obj_t * container = lv_obj_create(parent);
    lv_obj_remove_style_all(container);
    lv_obj_set_size(container, DIAL_WIDTH, DIAL_HEIGHT);
    lv_obj_set_pos(container, x, y);
    lv_obj_remove_flag(container, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);

    lv_obj_t * face = lv_obj_create(container);
    lv_obj_remove_style_all(face);
    lv_obj_set_size(face, DIAL_DIAMETER, DIAL_DIAMETER);
    lv_obj_set_pos(face, 0, 0);
    lv_obj_remove_flag(face, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_style_radius(face, 30, LV_PART_MAIN);
    lv_obj_set_style_bg_color(face, lv_color_black(), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(face, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_border_color(face, lv_color_make(120, 130, 140), LV_PART_MAIN);
    lv_obj_set_style_border_width(face, 1, LV_PART_MAIN);

    create_label(container, "FT", &consolas_25, lv_color_make(200, 200, 0), 10, 50, 60, LV_TEXT_ALIGN_CENTER);
    widget->value_label = create_label(container, "-", &consolas_40, white, 10, 100, 130, LV_TEXT_ALIGN_CENTER);
    create_label(container, "%", &consolas_20, lv_color_make(63, 154, 218), 60, 55, 20, LV_TEXT_ALIGN_RIGHT);
    create_label(container, "LTFT", &consolas_15, lv_color_make(200, 200, 0), 16, DIAL_DIAMETER - 94, 70, LV_TEXT_ALIGN_LEFT);
    widget->ltft_label = create_label(container, "", &consolas_20, white, 16, DIAL_DIAMETER - 78, 70, LV_TEXT_ALIGN_LEFT);
    create_label(container, "STFT", &consolas_15, lv_color_make(200, 200, 0), 16, DIAL_DIAMETER - 52, 70, LV_TEXT_ALIGN_LEFT);
    widget->stft_label = create_label(container, "", &consolas_20, white, 16, DIAL_DIAMETER - 36, 70, LV_TEXT_ALIGN_LEFT);

    for(int i = 0; i < DIAL_TICK_COUNT; i++) {
        int value = -(int)DIAL_RANGE + i * DIAL_STEP;
        double angle = value_to_angle(value);
        int width = value % 25 == 0 ? 6 : value % 10 == 0 ? 4 : 2;
        polar(angle, DIAL_TICK_INNER, &tick_points[i][0]);
        polar(angle, DIAL_TICK_OUTER, &tick_points[i][1]);
        create_line(container, tick_points[i], width, white);
        if(tick_texts[i] == NULL) continue;
        lv_point_precise_t label_center;
        polar(angle, DIAL_LABEL_RADIUS, &label_center);
        create_label(container, tick_texts[i], &consolas_20, white, (int)label_center.x - 20, (int)label_center.y - 11, 40, LV_TEXT_ALIGN_CENTER);
    }

    polar(0.0, DIAL_NEEDLE_OUTER - DIAL_NEEDLE_LENGTH, &widget->needle_points[0]);
    polar(0.0, DIAL_NEEDLE_OUTER, &widget->needle_points[1]);
    widget->needle = create_line(container, widget->needle_points, 6, white);
}

static void set_label_text(lv_obj_t * label, char * last_text, size_t size, const _vars * variable)
{
    char text[40];
    snprintf(text, sizeof(text), "%s", variable->str);
    if(strcmp(last_text, text) == 0) return;
    lv_label_set_text(label, text);
    snprintf(last_text, size, "%s", text);
}

void fuel_trim_dial_set_value(fuel_trim_dial_t * widget, const _vars * variable, const _vars * ltft, const _vars * stft)
{
    char text[sizeof(widget->last_text)];
    snprintf(text, sizeof(text), "%s", variable->str);
    lv_color_t color = variable->value < -DIAL_TOLERANCE || variable->value > DIAL_TOLERANCE ? lv_color_make(247, 97, 27) : lv_color_make(0, 200, 90);

    if(!widget->initialized || variable->value != widget->last_value) {
        double angle = value_to_angle(variable->value);
        polar(angle, DIAL_NEEDLE_OUTER - DIAL_NEEDLE_LENGTH, &widget->needle_points[0]);
        polar(angle, DIAL_NEEDLE_OUTER, &widget->needle_points[1]);
        lv_line_set_points_mutable(widget->needle, widget->needle_points, 2);
        widget->last_value = variable->value;
    }
    if(!widget->initialized || strcmp(widget->last_text, text) != 0) {
        lv_label_set_text(widget->value_label, text);
        strcpy(widget->last_text, text);
    }
    if(!widget->initialized || !lv_color_eq(widget->last_color, color)) {
        lv_obj_set_style_text_color(widget->value_label, color, LV_PART_MAIN);
        lv_obj_set_style_line_color(widget->needle, color, LV_PART_MAIN);
        widget->last_color = color;
    }
    set_label_text(widget->ltft_label, widget->last_ltft_text, sizeof(widget->last_ltft_text), ltft);
    set_label_text(widget->stft_label, widget->last_stft_text, sizeof(widget->last_stft_text), stft);
    widget->initialized = true;
}
