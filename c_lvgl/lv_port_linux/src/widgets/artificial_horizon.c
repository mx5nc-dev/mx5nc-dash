#include "artificial_horizon.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

LV_FONT_DECLARE(consolas_20)
LV_FONT_DECLARE(consolas_25)

typedef struct { double x, y; } point_t;

static void draw_ground_triangle(lv_layer_t * layer, point_t a, point_t b, point_t c)
{
    if(a.y > b.y) { point_t tmp = a; a = b; b = tmp; }
    if(a.y > c.y) { point_t tmp = a; a = c; c = tmp; }
    if(b.y > c.y) { point_t tmp = b; b = c; c = tmp; }
    if(c.y - a.y < 0.5) return;
    double t = (b.y - a.y) / (c.y - a.y);
    point_t split = {a.x + t * (c.x - a.x), b.y};
    /* Flat-top/bottom triangles avoid the software renderer's vertical-edge
     * shortcut when the third vertex lies above or below that edge. */
    point_t parts[2][3] = {{a, b, split}, {b, split, c}};
    for(int i = 0; i < 2; i++) {
        if(fabs(parts[i][2].y - parts[i][0].y) < 0.5) continue;
        lv_draw_triangle_dsc_t triangle;
        lv_draw_triangle_dsc_init(&triangle);
        triangle.color = lv_color_hex(ARTIFICIAL_HORIZON_GROUND_HEX);
        for(int j = 0; j < 3; j++) triangle.p[j] = (lv_point_precise_t){(int32_t)lround(parts[i][j].x), (int32_t)lround(parts[i][j].y)};
        lv_draw_triangle(layer, &triangle);
    }
}

static void draw_line(lv_layer_t * layer, double x1, double y1, double x2, double y2, lv_color_t color, int width)
{
    lv_draw_line_dsc_t line;
    lv_draw_line_dsc_init(&line);
    line.p1.x = (int32_t)lround(x1);
    line.p1.y = (int32_t)lround(y1);
    line.p2.x = (int32_t)lround(x2);
    line.p2.y = (int32_t)lround(y2);
    line.color = color;
    line.width = width;
    lv_draw_line(layer, &line);
}

static void draw_horizon(lv_event_t * event)
{
    artificial_horizon_t * widget = lv_event_get_user_data(event);
    if(!widget->valid) return;
    lv_layer_t * layer = lv_event_get_layer(event);
    lv_area_t area;
    lv_obj_get_coords(widget->display, &area);
    double cx = (area.x1 + area.x2) / 2.0, cy = (area.y1 + area.y2) / 2.0;
    double width = lv_area_get_width(&area), height = lv_area_get_height(&area);
    /* Right bank rotates the world left; nose up moves the horizon down. */
    double angle = widget->roll * M_PI / 180.0;
    double s = sin(angle), c = cos(angle), scale = height / 90.0;
    double offset = widget->pitch * scale;
    point_t corners[4] = {{area.x1, area.y1}, {area.x2, area.y1}, {area.x2, area.y2}, {area.x1, area.y2}};
    point_t ground[6];
    int count = 0;

    /* Clip the ground half-plane against the display, including inverted flight. */
    for(int i = 0; i < 4; i++) {
        point_t a = corners[i], b = corners[(i + 1) % 4];
        double da = s * (a.x - cx) + c * (a.y - cy) - offset;
        double db = s * (b.x - cx) + c * (b.y - cy) - offset;
        if(da >= 0.0) ground[count++] = a;
        if((da >= 0.0) != (db >= 0.0)) {
            double t = da / (da - db);
            ground[count++] = (point_t){a.x + t * (b.x - a.x), a.y + t * (b.y - a.y)};
        }
    }
    for(int i = 1; i + 1 < count; i++) {
        draw_ground_triangle(layer, ground[0], ground[i], ground[i + 1]);
    }
    /* Cover anti-aliasing seams along internal polygon diagonals. */
    for(int i = 2; i + 1 < count; i++) draw_line(layer, ground[0].x, ground[0].y, ground[i].x, ground[i].y, lv_color_hex(ARTIFICIAL_HORIZON_GROUND_HEX), 2);

    double hx = cx + s * offset, hy = cy + c * offset;
    double span = hypot(width, height);
    /* Fixed symbols were designed for a 368 px high display. */
    double u = LV_MIN(width, height) / 368.0;
    int thick = LV_MAX(2, (int)lround(5 * u));
    draw_line(layer, hx - c * span, hy + s * span, hx + c * span, hy - s * span, lv_color_white(), 3);
    for(int degrees = -30; degrees <= 30; degrees += 10) {
        if(degrees == 0) continue;
        double distance = offset - degrees * scale;
        double x = cx + s * distance, y = cy + c * distance;
        double half = (degrees % 20 == 0 ? 50 : 30) * u;
        draw_line(layer, x - c * half, y + s * half, x + c * half, y - s * half, lv_color_white(), 2);
    }

    /* Fixed bank scale and a moving roll pointer above the aircraft symbol. */
    double radius = LV_MIN(width, height) * 0.42;
    for(int degrees = -60; degrees <= 60; degrees += 15) {
        double tick = degrees * M_PI / 180.0;
        double inner = radius - (degrees % 30 == 0 ? 16 : 9) * u;
        draw_line(layer, cx + sin(tick) * inner, cy - cos(tick) * inner, cx + sin(tick) * radius, cy - cos(tick) * radius, lv_color_white(), 2);
    }
    lv_color_t yellow = lv_color_make(200, 200, 0);
    draw_line(layer, cx - s * (radius - 24 * u), cy - c * (radius - 24 * u), cx - s * (radius - 8 * u), cy - c * (radius - 8 * u), yellow, thick);
    draw_line(layer, cx - 100 * u, cy, cx - 28 * u, cy, yellow, thick);
    draw_line(layer, cx + 28 * u, cy, cx + 100 * u, cy, yellow, thick);
    draw_line(layer, cx - 28 * u, cy, cx - 28 * u, cy + 14 * u, yellow, thick);
    draw_line(layer, cx + 28 * u, cy, cx + 28 * u, cy + 14 * u, yellow, thick);
    draw_line(layer, cx - 8 * u, cy, cx + 8 * u, cy, yellow, thick);
}

void artificial_horizon_create(artificial_horizon_t * widget, lv_obj_t * parent, int x, int y, int width, int height)
{
    *widget = (artificial_horizon_t){0};
    widget->container = lv_obj_create(parent);
    lv_obj_set_pos(widget->container, x, y);
    lv_obj_set_size(widget->container, width, height);
    lv_obj_remove_flag(widget->container, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_pad_all(widget->container, 10, 0);
    lv_obj_set_style_bg_color(widget->container, lv_color_make(25, 30, 36), 0);
    lv_obj_set_style_border_color(widget->container, lv_color_make(120, 130, 140), 0);
    lv_obj_set_style_border_width(widget->container, 1, 0);
    lv_obj_set_style_radius(widget->container, 10, 0);

    widget->display = lv_obj_create(widget->container);
    lv_obj_remove_style_all(widget->display);
    lv_obj_set_pos(widget->display, 0, 0);
    lv_obj_set_size(widget->display, width - 22, height - 50);
    lv_obj_remove_flag(widget->display, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_style_bg_opa(widget->display, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(widget->display, lv_color_hex(ARTIFICIAL_HORIZON_INVALID_HEX), 0);
    lv_obj_add_event_cb(widget->display, draw_horizon, LV_EVENT_DRAW_MAIN_END, widget);

    widget->missing_label = lv_label_create(widget->display);
    lv_label_set_text_static(widget->missing_label, "NO IMU DATA");
    lv_obj_set_style_text_font(widget->missing_label, &consolas_25, 0);
    lv_obj_set_style_text_color(widget->missing_label, lv_color_make(200, 200, 0), 0);
    lv_obj_center(widget->missing_label);

    widget->values_label = lv_label_create(widget->container);
    lv_obj_set_style_text_font(widget->values_label, &consolas_20, 0);
    lv_obj_set_style_text_color(widget->values_label, lv_color_white(), 0);
    lv_obj_align(widget->values_label, LV_ALIGN_BOTTOM_MID, 0, 0);
    lv_label_set_text_static(widget->values_label, "ROLL --°  PITCH --°");
}

void artificial_horizon_set_values(artificial_horizon_t * widget, double roll, double pitch, bool valid)
{
    valid = valid && isfinite(roll) && isfinite(pitch);
    if(widget->valid != valid || (valid && (widget->roll != roll || widget->pitch != pitch))) {
        widget->roll = roll;
        widget->pitch = pitch;
        widget->valid = valid;
        lv_obj_set_style_bg_color(widget->display, lv_color_hex(valid ? ARTIFICIAL_HORIZON_SKY_HEX : ARTIFICIAL_HORIZON_INVALID_HEX), 0);
        if(valid) lv_obj_add_flag(widget->missing_label, LV_OBJ_FLAG_HIDDEN);
        else lv_obj_remove_flag(widget->missing_label, LV_OBJ_FLAG_HIDDEN);
        lv_obj_invalidate(widget->display);
    }
    char text[80];
    if(valid) snprintf(text, sizeof(text), "ROLL %+.1f°  PITCH %+.1f°", roll, pitch);
    else snprintf(text, sizeof(text), "ROLL --°  PITCH --°");
    if(strcmp(widget->last_text, text) != 0) {
        lv_label_set_text(widget->values_label, text);
        strcpy(widget->last_text, text);
    }
}