#include "rpm_bar.h"

#define RPM_BAR_WIDTH 1280
#define RPM_BAR_HEIGHT 160
#define RPM_BAR_TICK_COUNT 40

static lv_style_t indicator_style;
static lv_style_t bar_style;
static bool styles_initialized;

static void init_styles(void)
{
    if(styles_initialized) return;

    lv_style_init(&indicator_style);
    lv_style_set_bg_opa(&indicator_style, LV_OPA_COVER);
    lv_style_set_bg_color(&indicator_style, lv_color_make(0, 200, 0));
    lv_style_set_bg_grad_color(&indicator_style, lv_color_make(200, 0, 0));
    lv_style_set_bg_grad_dir(&indicator_style, LV_GRAD_DIR_HOR);

    lv_style_init(&bar_style);
    lv_style_set_radius(&bar_style, 0);

    styles_initialized = true;
}

static void draw_ticks(lv_event_t * event)
{
    lv_obj_t * bar = lv_event_get_target_obj(event);
    lv_layer_t * layer = lv_event_get_layer(event);
    int width = lv_obj_get_width(bar);
    int height = lv_obj_get_height(bar);
    int y = lv_obj_get_y(bar);

    lv_draw_line_dsc_t line_dsc;
    lv_draw_line_dsc_init(&line_dsc);
    line_dsc.color = lv_color_black();
    line_dsc.width = 4;
    line_dsc.round_end = 1;
    line_dsc.round_start = 1;
    line_dsc.p1.y = y;
    line_dsc.p2.y = y + height;

    for(int index = 0; index < RPM_BAR_TICK_COUNT; index++) {
        int x = index * (width / RPM_BAR_TICK_COUNT);
        line_dsc.p1.x = x;
        line_dsc.p2.x = x;
        lv_draw_line(layer, &line_dsc);
    }
}

static void create_mask(lv_obj_t * parent)
{
    LV_DRAW_BUF_DEFINE_STATIC(draw_buffer, RPM_BAR_WIDTH, RPM_BAR_HEIGHT, LV_COLOR_FORMAT_ARGB8888);
    LV_DRAW_BUF_INIT_STATIC(draw_buffer);

    lv_obj_t * canvas = lv_canvas_create(parent);
    lv_canvas_set_draw_buf(canvas, &draw_buffer);
    lv_canvas_fill_bg(canvas, lv_color_hex3(0xccc), LV_OPA_TRANSP);
    lv_obj_set_pos(canvas, 0, 20);

    lv_layer_t layer;
    lv_canvas_init_layer(canvas, &layer);

    lv_draw_triangle_dsc_t upper_triangle;
    lv_draw_triangle_dsc_init(&upper_triangle);
    upper_triangle.p[0].x = 0;
    upper_triangle.p[0].y = 0;
    upper_triangle.p[1].x = 200;
    upper_triangle.p[1].y = 0;
    upper_triangle.p[2].x = 0;
    upper_triangle.p[2].y = RPM_BAR_HEIGHT / 1.6;
    upper_triangle.color = lv_color_black();
    upper_triangle.opa = LV_OPA_COVER;
    lv_draw_triangle(&layer, &upper_triangle);

    lv_draw_triangle_dsc_t lower_triangle;
    lv_draw_triangle_dsc_init(&lower_triangle);
    lower_triangle.p[0].x = 0;
    lower_triangle.p[0].y = RPM_BAR_HEIGHT;
    lower_triangle.p[1].x = 200;
    lower_triangle.p[1].y = RPM_BAR_HEIGHT / 1.6;
    lower_triangle.p[2].x = 200;
    lower_triangle.p[2].y = RPM_BAR_HEIGHT;
    lower_triangle.color = lv_color_black();
    lower_triangle.opa = LV_OPA_COVER;
    lv_draw_triangle(&layer, &lower_triangle);

    lv_draw_rect_dsc_t rectangle;
    lv_draw_rect_dsc_init(&rectangle);
    rectangle.bg_color = lv_color_black();
    lv_area_t coordinates = {
        lower_triangle.p[1].x,
        lower_triangle.p[1].y,
        RPM_BAR_WIDTH,
        lower_triangle.p[2].y,
    };
    lv_draw_rect(&layer, &rectangle, &coordinates);

    lv_canvas_finish_layer(canvas, &layer);
}

void dash1_rpm_bar_create(dash1_rpm_bar_t * widget, lv_obj_t * parent,
                          int32_t minimum, int32_t maximum)
{
    init_styles();

    widget->bar = lv_bar_create(parent);
    lv_bar_set_orientation(widget->bar, LV_BAR_ORIENTATION_HORIZONTAL);
    lv_bar_set_range(widget->bar, minimum, maximum);
    lv_obj_set_size(widget->bar, RPM_BAR_WIDTH, RPM_BAR_HEIGHT);
    lv_obj_set_pos(widget->bar, 0, 20);
    lv_obj_add_style(widget->bar, &indicator_style, LV_PART_INDICATOR);
    lv_obj_add_style(widget->bar, &bar_style, LV_PART_MAIN);
    lv_obj_add_style(widget->bar, &bar_style, LV_PART_INDICATOR);
    lv_obj_add_event_cb(widget->bar, draw_ticks, LV_EVENT_DRAW_MAIN_END, NULL);

    create_mask(parent);
}

void dash1_rpm_bar_set_value(dash1_rpm_bar_t * widget, int32_t value)
{
    lv_bar_set_value(widget->bar, value, LV_ANIM_OFF);
}
