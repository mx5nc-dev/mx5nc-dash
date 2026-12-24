#include "dash_imu.h"
#include "vars.h"
#include "thread_imu.h"
#include "widgets/measurement_chart.h"
#include "widgets/artificial_horizon.h"
#include "widgets/metric_box.h"

LV_FONT_DECLARE(consolas_25)

static measurement_chart_t acceleration[3];
static artificial_horizon_t attitude;
static metric_box_t yaw_metric;
static metric_box_t gyro_z_metric;
static lv_obj_t * calibration_button;
static lv_obj_t * calibration_label;
static int last_calibration_state = -1;

static void calibration_clicked(lv_event_t * event)
{
    LV_UNUSED(event);
    imu_request_calibration();
}

void create_dash_imu(lv_obj_t * screen)
{
    lv_obj_set_user_data(screen, "dash_imu");
    lv_obj_set_style_bg_color(screen, lv_color_black(), 0);
    lv_obj_remove_flag(screen, LV_OBJ_FLAG_SCROLLABLE);
    const uint32_t colors[] = {0x00ffff, 0x00ff00, 0xff8c00};
    static const char * titles[3] = {"LATERAL", "LONGITUDINAL", "VERTICAL"};
    for(int i = 0; i < 3; i++) {
        const _vars * v = get_var(IMU_ACC_X + i);
        measurement_chart_create(&acceleration[i], screen, titles[i], v->unit, 15, Y_ORIGIN + 10 + i * 225, 650, 215, -1, 1, 0.2, lv_color_hex(colors[i]));
    }
    artificial_horizon_create(&attitude, screen, 680, Y_ORIGIN + 10, 292, 220);
    metric_box_create(&yaw_metric, screen, get_var(IMU_YAW)->name, get_var(IMU_YAW)->unit, 982, Y_ORIGIN + 10);
    metric_box_create(&gyro_z_metric, screen, get_var(IMU_GYRO_Z)->name, get_var(IMU_GYRO_Z)->unit, 982, Y_ORIGIN + 110);

    lv_obj_t * hint = lv_label_create(screen);
    lv_label_set_text_static(hint, "CALIBRATION\nKeep vehicle stationary");
    lv_obj_set_style_text_font(hint, &consolas_25, 0);
    lv_obj_set_style_text_color(hint, lv_color_make(150, 150, 150), 0);
    lv_obj_set_pos(hint, 680, Y_ORIGIN + 510);

    calibration_button = lv_button_create(screen);
    lv_obj_set_pos(calibration_button, 680, Y_ORIGIN + 575);
    lv_obj_set_size(calibration_button, 585, 90);
    lv_obj_remove_flag(calibration_button, LV_OBJ_FLAG_PRESS_LOCK);
    lv_obj_add_event_cb(calibration_button, calibration_clicked, LV_EVENT_CLICKED, NULL);
    calibration_label = lv_label_create(calibration_button);
    lv_obj_set_style_text_font(calibration_label, &consolas_25, 0);
    lv_obj_set_style_text_align(calibration_label, LV_TEXT_ALIGN_CENTER, 0);
    lv_label_set_text_static(calibration_label, "IMU CALIBRATION\nnot calibrated");
    lv_obj_center(calibration_label);
    last_calibration_state = -1;
}

void update_dash_imu(void)
{
    uint32_t now = lv_tick_get();
    for(int i = 0; i < 3; i++) {
        const _vars * v = get_var(IMU_ACC_X + i);
        measurement_chart_update(&acceleration[i], v->value, v->refreshed > 0, now);
    }
    const _vars * roll = get_var(IMU_ROLL), * pitch = get_var(IMU_PITCH);
    artificial_horizon_set_values(&attitude, roll->value, pitch->value, roll->refreshed > 0 && pitch->refreshed > 0);
    metric_box_set_value(&yaw_metric, get_var(IMU_YAW));
    metric_box_set_value(&gyro_z_metric, get_var(IMU_GYRO_Z));

    imu_info_t info;
    imu_get_info(&info);
    if((int)info.calibration_state != last_calibration_state) {
        static const char * states[] = {"not calibrated", "in progress...", "OK", "FAILED"};
        int state = info.calibration_state;
        if(state < IMU_CALIB_NONE || state > IMU_CALIB_FAILED) state = IMU_CALIB_FAILED;
        lv_label_set_text_fmt(calibration_label, "IMU CALIBRATION\n%s", states[state]);
        if(state == IMU_CALIB_RUNNING) lv_obj_add_state(calibration_button, LV_STATE_DISABLED);
        else lv_obj_remove_state(calibration_button, LV_STATE_DISABLED);
        last_calibration_state = info.calibration_state;
    }
}