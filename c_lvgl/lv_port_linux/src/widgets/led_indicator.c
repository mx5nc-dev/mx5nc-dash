#include "led_indicator.h"

LV_FONT_DECLARE(consolas_20)

#define LED_INDICATOR_WIDTH 120
#define LED_INDICATOR_HEIGHT 80

static lv_style_t title_style;
static bool style_initialized;

static void init_style(void)
{
    if(style_initialized) return;

    lv_style_init(&title_style);
    lv_style_set_text_color(&title_style, lv_color_make(200, 200, 0));

    style_initialized = true;
}

void led_indicator_create(led_indicator_t * widget, lv_obj_t * parent,
                          const char * title, var_type_t type, int x, int y)
{
    init_style();

    lv_obj_t * title_label = lv_label_create(parent);
    lv_label_set_text_static(title_label, title);
    lv_obj_set_width(title_label, LED_INDICATOR_WIDTH);
    lv_obj_set_pos(title_label, x + 5, y + 3);
    lv_obj_set_style_text_font(title_label, &consolas_20, LV_PART_MAIN);
    lv_obj_set_style_text_align(title_label, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
    lv_obj_add_style(title_label, &title_style, LV_PART_MAIN);

    widget->led = lv_led_create(parent);
    lv_obj_set_size(widget->led, 40, 40);
    lv_obj_set_pos(widget->led, x + (LED_INDICATOR_WIDTH/2-10), y + 35);
    widget->type = type;
    lv_color_t color = lv_color_make(128, 128, 128);
    if(type == INFO) color = lv_color_make(0, 200, 0);
    else if(type == WARN) color = lv_color_make(255, 0, 0);
    else if(type == STATUS) color = lv_color_make(247, 97, 27);
    lv_led_set_color(widget->led, color);
    lv_led_off(widget->led);
}

void led_indicator_set_value(led_indicator_t * widget, const _vars * variable)
{
    bool enabled = variable->value != 0;
    bool has_data = variable->refreshed > 0;
    if(widget->initialized && widget->last_enabled == enabled && widget->last_has_data == has_data) return;
    if(widget->type == STATUS) {
        if(!has_data) {
            lv_led_set_color(widget->led, lv_color_make(247, 97, 27));
            lv_led_off(widget->led);
        }
        else {
            lv_led_set_color(widget->led, enabled ? lv_color_make(0, 200, 0) : lv_color_make(247, 97, 27));
            lv_led_on(widget->led);
        }
    }
    else if(enabled) lv_led_on(widget->led);
    else lv_led_off(widget->led);
    widget->last_enabled = enabled;
    widget->last_has_data = has_data;
    widget->initialized = true;
}

void led_indicator_get_size(int * width, int * height)
{
    *width = LED_INDICATOR_WIDTH;
    *height = LED_INDICATOR_HEIGHT;
}