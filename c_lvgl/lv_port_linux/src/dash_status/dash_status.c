#define _GNU_SOURCE
#include "dash_status.h"
#include "version.h"
#include "thread_can.h"
#include "thread_gps.h"
#include "thread_serial.h"
#include "thread_imu.h"
#include "vars.h"
#include "widgets/stat_panel.h"
#include "lvgl/src/display/lv_display_private.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/statvfs.h>
#include <sys/sysinfo.h>
#include <unistd.h>

LV_FONT_DECLARE(consolas_25)
LV_FONT_DECLARE(consolas_35)

#define DASH_STATUS_REFRESH_PERIOD_MS 250

#define DASH_STATUS_X 20
#define DASH_STATUS_GAP 10
#define DASH_STATUS_ROW_GAP 14
#define DASH_STATUS_WIDTH 610
#define DASH_STATUS_ROW1_HEIGHT 176 /* SYSTEM (4 lines) / RENDERING (3 lines) */
#define DASH_STATUS_ROW2_HEIGHT 148 /* CAN (2 lines) / GPS (3 lines) */
#define DASH_STATUS_ROW3_HEIGHT 120 /* SPARTAN V3 (2 lines) / WT901C (IMU) (2 lines) */
#define DASH_STATUS_ROW4_HEIGHT 148 /* SERIAL (3 lines) */
#define DASH_STATUS_ROW1_Y (60 + Y_ORIGIN)
#define DASH_STATUS_ROW2_Y (DASH_STATUS_ROW1_Y + DASH_STATUS_ROW1_HEIGHT + DASH_STATUS_ROW_GAP)
#define DASH_STATUS_ROW3_Y (DASH_STATUS_ROW2_Y + DASH_STATUS_ROW2_HEIGHT + DASH_STATUS_ROW_GAP)
#define DASH_STATUS_ROW4_Y (DASH_STATUS_ROW3_Y + DASH_STATUS_ROW3_HEIGHT + DASH_STATUS_ROW_GAP)

static lv_obj_t *system_value;
static lv_obj_t *render_value;
static lv_obj_t *can_value;
static lv_obj_t *gps_value;
static lv_obj_t *spartan_value;
static lv_obj_t *imu_value;
static lv_obj_t *serial_value;
static char last_system[256];
static char last_render[160];
static char last_can[128];
static char last_gps[256];
static char last_spartan[128];
static char last_imu[128];
static char last_serial[3 * SERIAL_MESSAGE_MAX_LEN + 8];
static unsigned long long previous_cpu_total;
static unsigned long long previous_cpu_idle;

static void set_text_if_changed(lv_obj_t *label, char *cache, size_t cache_size, const char *text);

static const char *renderer_name(void)
{
#if APP_USE_SDL
    return "SDL";
#else
    return "Framebuffer";
#endif
}

static void update_lvgl_stats(lv_observer_t *observer, lv_subject_t *subject)
{
    LV_UNUSED(observer);
    const lv_sysmon_perf_info_t *performance = lv_subject_get_pointer(subject);
    char text[160];
    snprintf(text, sizeof(text), "renderer %s\nFPS %u  frame %u ms\nrender %u ms  flush %u ms",
             renderer_name(), performance->calculated.fps,
             performance->calculated.render_avg_time + performance->calculated.flush_avg_time,
             performance->calculated.render_avg_time, performance->calculated.flush_avg_time);
    set_text_if_changed(render_value, last_render, sizeof(last_render), text);
}

static void set_text_if_changed(lv_obj_t *label, char *cache, size_t cache_size, const char *text)
{
    if(strcmp(cache, text) == 0) return;
    lv_label_set_text(label, text);
    snprintf(cache, cache_size, "%s", text);
}

static lv_obj_t *create_section(lv_obj_t *screen, const char *title, int x, int y, int height, lv_obj_t **value)
{
    lv_obj_t *panel = dash_status_stat_panel_create(screen, title, x, y, DASH_STATUS_WIDTH, height);
    *value = dash_status_stat_panel_create_value(panel);
    return panel;
}

static double get_cpu_usage(void)
{
    FILE *file = fopen("/proc/stat", "r");
    unsigned long long user, nice, system, idle, iowait, irq, softirq, steal;
    if(file == NULL) return -1.0;
    int count = fscanf(file, "cpu %llu %llu %llu %llu %llu %llu %llu %llu", &user, &nice, &system, &idle, &iowait, &irq, &softirq, &steal);
    fclose(file);
    if(count != 8) return -1.0;
    unsigned long long total = user + nice + system + idle + iowait + irq + softirq + steal;
    unsigned long long idle_total = idle + iowait;
    if(previous_cpu_total == 0 || total <= previous_cpu_total) {
        previous_cpu_total = total;
        previous_cpu_idle = idle_total;
        return -1.0;
    }
    unsigned long long total_delta = total - previous_cpu_total;
    unsigned long long idle_delta = idle_total - previous_cpu_idle;
    previous_cpu_total = total;
    previous_cpu_idle = idle_total;
    return 100.0 * (double)(total_delta - idle_delta) / (double)total_delta;
}

static int get_cpu_temperature(void)
{
    const char *paths[] = {"/sys/class/thermal/thermal_zone0/temp", "/sys/class/hwmon/hwmon0/temp1_input"};
    for(size_t index = 0; index < sizeof(paths) / sizeof(paths[0]); index++) {
        FILE *file = fopen(paths[index], "r");
        int temperature;
        if(file != NULL) {
            int count = fscanf(file, "%d", &temperature);
            fclose(file);
            if(count == 1) return temperature / 1000;
        }
    }
    return -1;
}

static int get_cpu_frequency(void)
{
    FILE *file = fopen("/sys/devices/system/cpu/cpu0/cpufreq/scaling_cur_freq", "r");
    unsigned int frequency;
    if(file == NULL) return -1;
    int count = fscanf(file, "%u", &frequency);
    fclose(file);
    return count == 1 ? (int)(frequency / 1000) : -1;
}

void create_dash_status(lv_obj_t *screen)
{
    lv_obj_set_user_data(screen, "dash_status");
    char title[160];
    snprintf(title, sizeof(title), "MX5 NC DASH  |  %s  |  LVGL %d.%d.%d", APP_GIT_VERSION, LVGL_VERSION_MAJOR, LVGL_VERSION_MINOR, LVGL_VERSION_PATCH);

    lv_obj_set_style_bg_color(screen, lv_color_make(8, 11, 14), LV_PART_MAIN);
    lv_obj_t *header = lv_label_create(screen);
    lv_label_set_text(header, title);
    lv_obj_set_style_text_font(header, &consolas_35, 0);
    lv_obj_set_style_text_color(header, lv_color_make(220, 225, 230), 0);
    lv_obj_set_pos(header, DASH_STATUS_X, 12 + Y_ORIGIN);

    create_section(screen, "SYSTEM", DASH_STATUS_X, DASH_STATUS_ROW1_Y, DASH_STATUS_ROW1_HEIGHT, &system_value);
    create_section(screen, "RENDERING", DASH_STATUS_X + DASH_STATUS_WIDTH + DASH_STATUS_GAP, DASH_STATUS_ROW1_Y, DASH_STATUS_ROW1_HEIGHT, &render_value);
    lv_label_set_text(render_value, "Measuring...");
    lv_display_t *display = lv_display_get_default();
    if(display != NULL) lv_subject_add_observer_obj(&display->perf_sysmon_backend.subject, update_lvgl_stats, render_value, NULL);
    create_section(screen, "CAN", DASH_STATUS_X, DASH_STATUS_ROW2_Y, DASH_STATUS_ROW2_HEIGHT, &can_value);
    create_section(screen, "GPS", DASH_STATUS_X + DASH_STATUS_WIDTH + DASH_STATUS_GAP, DASH_STATUS_ROW2_Y, DASH_STATUS_ROW2_HEIGHT, &gps_value);
    create_section(screen, "SPARTAN V3", DASH_STATUS_X, DASH_STATUS_ROW3_Y, DASH_STATUS_ROW3_HEIGHT, &spartan_value);
    create_section(screen, "WT901C (IMU)", DASH_STATUS_X + DASH_STATUS_WIDTH + DASH_STATUS_GAP, DASH_STATUS_ROW3_Y, DASH_STATUS_ROW3_HEIGHT, &imu_value);

    lv_obj_t *serial_panel = dash_status_stat_panel_create(screen, "SERIAL", DASH_STATUS_X, DASH_STATUS_ROW4_Y,
                                                      DASH_STATUS_WIDTH * 2 + DASH_STATUS_GAP, DASH_STATUS_ROW4_HEIGHT);
    serial_value = dash_status_stat_panel_create_value(serial_panel);
}

void update_dash_status(void)
{
    static uint32_t last_update;
    uint32_t now_tick = lv_tick_get();
    if(last_update != 0 && now_tick - last_update < DASH_STATUS_REFRESH_PERIOD_MS) return;
    last_update = now_tick;

    char text[256];
    struct sysinfo memory;
    struct statvfs storage;
    double load[3] = {0.0, 0.0, 0.0};
    double cpu_usage = get_cpu_usage();
    int frequency = get_cpu_frequency();
    int temperature = get_cpu_temperature();
    unsigned long memory_mb = 0;
    unsigned long long storage_gb = 0;
    getloadavg(load, 3);
    if(sysinfo(&memory) == 0) memory_mb = (memory.freeram + memory.bufferram) * memory.mem_unit / (1024 * 1024);
    if(statvfs("/", &storage) == 0) storage_gb = (unsigned long long)storage.f_bavail * storage.f_frsize / (1024ULL * 1024ULL * 1024ULL);
    snprintf(text, sizeof(text), "CPU %.1f%%  load %.2f %.2f %.2f\n%d MHz  %d C\nRAM %lu MB\nstorage %llu GB",
             cpu_usage, load[0], load[1], load[2], frequency, temperature, memory_mb, storage_gb);
    set_text_if_changed(system_value, last_system, sizeof(last_system), text);

    snprintf(text, sizeof(text), "RX %u PID/s\nTX %u PID/s  errors %u", stats.nb_pids_rx_per_sec, stats.nb_pids_tx_per_sec, stats.nb_pids_tx_error_per_sec);
    set_text_if_changed(can_value, last_can, sizeof(last_can), text);

    gps_info_t gps;
    gps_get_info(&gps);
    if(!gps.available) {
        snprintf(text, sizeof(text), "No fix");
    }
    else {
        char position[64] = "position n/a";
        char speed[32] = "speed n/a";
        if(gps.has_position) snprintf(position, sizeof(position), "%.6f  %.6f  %.0f m", gps.latitude, gps.longitude, gps.has_altitude ? gps.altitude_m : 0.0);
        if(gps.has_speed) snprintf(speed, sizeof(speed), "speed %.1f km/h", gps.speed_kmh);
        snprintf(text, sizeof(text), "fix %s  sat %d\n%s\n%s", gps.mode == 3 ? "3D" : gps.mode == 2 ? "2D" : "none", gps.satellites, position, speed);
    }
    set_text_if_changed(gps_value, last_gps, sizeof(last_gps), text);

    _vars *spartan_status = get_var(SPARTAN_STATUS);
    _vars *spartan_temp = get_var(SPARTAN_TEMP);
    _vars *spartan_lambda = get_var(SPARTAN_LAMBDA);
    if(spartan_status->refreshed == 0) {
        snprintf(text, sizeof(text), "No data");
    }
    else {
        const char *status_text = (int)spartan_status->value == SPARTAN_STATUS_WAITING_FOR_TRIGGER ? "waiting for trigger" :
                                  (int)spartan_status->value == SPARTAN_STATUS_HEATING ? "heating" :
                                  (int)spartan_status->value == SPARTAN_STATUS_NORMAL_OPERATION ? "normal operation" : "reserved";
        snprintf(text, sizeof(text), "status %s  temp %.0f C\nlambda %.3f", status_text, spartan_temp->value, spartan_lambda->value);
    }
    set_text_if_changed(spartan_value, last_spartan, sizeof(last_spartan), text);

    imu_info_t imu;
    imu_get_info(&imu);
    if(!imu.available || imu_now_ms() - imu.last_update_ms > IMU_DATA_TIMEOUT_MS) {
        snprintf(text, sizeof(text), "No data");
    }
    else {
        snprintf(text, sizeof(text), "roll %.1f  pitch %.1f  yaw %.1f\nacc %.2f %.2f %.2f g  %.1f C",
                 imu.angle_deg[0], imu.angle_deg[1], imu.angle_deg[2],
                 imu.acc_g[0], imu.acc_g[1], imu.acc_g[2], imu.temperature_c);
    }
    set_text_if_changed(imu_value, last_imu, sizeof(last_imu), text);

    serial_history_t serial_history;
    serial_get_history(&serial_history);
    char serial_text[3 * SERIAL_MESSAGE_MAX_LEN + 8];
    if(serial_history.count == 0) {
        snprintf(serial_text, sizeof(serial_text), "No data");
    }
    else {
        serial_text[0] = '\0';
        for(int i = 0; i < serial_history.count; i++) {
            if(i > 0) strncat(serial_text, "\n", sizeof(serial_text) - strlen(serial_text) - 1);
            strncat(serial_text, serial_history.messages[i], sizeof(serial_text) - strlen(serial_text) - 1);
        }
    }
    set_text_if_changed(serial_value, last_serial, sizeof(last_serial), serial_text);
}
