#include <pthread.h>
#include "thread_affinity.h"

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <assert.h>

#include <string.h>

#include <time.h>
#include <errno.h>

#include <net/if.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <fcntl.h>
#include <linux/rtc.h>

#include <gps.h>
#include <math.h>

#include "thread_gps.h"
#include "vars.h"

pthread_t th_gps;
pthread_t th_gps_tx;

char gpsavailable=0;
static gps_info_t gps_info;
static pthread_mutex_t gps_info_mutex = PTHREAD_MUTEX_INITIALIZER;

#define SERVER_NAME         "localhost"
#define SERVER_PORT         "2947"

#define GPS_CLOCK_SYNC_THRESHOLD_SEC 2.0
#define GPS_RTC_WRITE_PERIOD_SEC 30
#define RTC_DEVICE_PATH "/dev/rtc0"

#define MODE_STR_NUM 4
static char *mode_str[MODE_STR_NUM] = {
    "n/a",
    "None",
    "2D",
    "3D"
};

char *strgpstime;

#define GPS_POSITION_MIN_DT 0.2
#define GPS_POSITION_MAX_DT 5.0
#define GPS_POSITION_SPEED_MAX_KMH 300.0

static double last_fix_lat, last_fix_lon, last_fix_time_sec;
static char has_last_fix = 0;
static time_t last_rtc_write_time = 0;

static void write_rtc_from_time(time_t t)
{
    int fd = open(RTC_DEVICE_PATH, O_RDONLY);
    if(fd < 0) {
        printf("[GPS] Failed to open %s for RTC write: %s\n", RTC_DEVICE_PATH, strerror(errno));
        return;
    }
    struct tm utc_tm;
    gmtime_r(&t, &utc_tm); /* the hardware RTC is conventionally kept in UTC */
    struct rtc_time rtc_tm = {
        .tm_sec = utc_tm.tm_sec, .tm_min = utc_tm.tm_min, .tm_hour = utc_tm.tm_hour,
        .tm_mday = utc_tm.tm_mday, .tm_mon = utc_tm.tm_mon, .tm_year = utc_tm.tm_year,
        .tm_wday = utc_tm.tm_wday, .tm_yday = utc_tm.tm_yday, .tm_isdst = utc_tm.tm_isdst
    };
    if(ioctl(fd, RTC_SET_TIME, &rtc_tm) < 0)
        printf("[GPS] Failed to write RTC: %s\n", strerror(errno));
    else
        printf("[GPS] RTC updated from GPS time\n");
    close(fd);
}

static double haversine_km(double lat1, double lon1, double lat2, double lon2)
{
    const double earth_radius_km = 6371.0;
    double dlat = (lat2 - lat1) * M_PI / 180.0;
    double dlon = (lon2 - lon1) * M_PI / 180.0;
    double a = sin(dlat / 2) * sin(dlat / 2) +
               cos(lat1 * M_PI / 180.0) * cos(lat2 * M_PI / 180.0) * sin(dlon / 2) * sin(dlon / 2);
    a = fmax(0.0, fmin(1.0, a));
    return earth_radius_km * 2 * atan2(sqrt(a), sqrt(1 - a));
}

/* Builds a UBX frame (sync, class, id, length, payload, checksum) as a hex string for gpsd's "hexdata". */
static void ubx_frame_hex(char * out, uint8_t msg_class, uint8_t msg_id, const uint8_t * payload, uint16_t len)
{
    uint8_t frame[64] = {0xB5, 0x62, msg_class, msg_id, len & 0xFF, len >> 8};
    uint8_t ck_a = 0, ck_b = 0;
    memcpy(&frame[6], payload, len);
    for(int i = 2; i < 6 + len; i++) {
        ck_a += frame[i];
        ck_b += ck_a;
    }
    frame[6 + len] = ck_a;
    frame[7 + len] = ck_b;
    for(int i = 0; i < 8 + len; i++) sprintf(&out[i * 2], "%02x", frame[i]);
}

/* By default this u-blox receiver only sends NAV-SOL, which gives the position as ECEF
 * (Earth-Centered Earth-Fixed: X/Y/Z in cm from the Earth's center), not as lat/lon.
 * With NAV-SOL alone, gpsd kept publishing a frozen lat/lon (last value seen at startup)
 * while only the time advanced. So we enable:
 *  - NAV-POSLLH (01 02): position directly in WGS84 lat/lon/height,
 *  - NAV-VELNED (01 12): speed and heading in North/East/Down frame,
 *  - CFG-RATE   (06 08): measurement period 500 ms, i.e. 2 Hz updates.
 * Sent at each connection to gpsd, so nothing needs to be saved in the receiver. */
static void configure_ublox_receiver(struct gps_data_t * gpsdata, const char * device_path)
{
    static const uint8_t cfg_msg_posllh[] = {0x01, 0x02, 1};
    static const uint8_t cfg_msg_velned[] = {0x01, 0x12, 1};
    static const uint8_t cfg_rate_2hz[] = {0xF4, 0x01, 0x01, 0x00, 0x01, 0x00}; /* 500 ms, 1 cycle, GPS time */
    char hex[2 * 64 + 1];

    ubx_frame_hex(hex, 0x06, 0x01, cfg_msg_posllh, sizeof(cfg_msg_posllh));
    gps_send(gpsdata, "?DEVICE={\"path\":\"%s\",\"hexdata\":\"%s\"}\n", device_path, hex);
    ubx_frame_hex(hex, 0x06, 0x01, cfg_msg_velned, sizeof(cfg_msg_velned));
    gps_send(gpsdata, "?DEVICE={\"path\":\"%s\",\"hexdata\":\"%s\"}\n", device_path, hex);
    ubx_frame_hex(hex, 0x06, 0x08, cfg_rate_2hz, sizeof(cfg_rate_2hz));
    gps_send(gpsdata, "?DEVICE={\"path\":\"%s\",\"hexdata\":\"%s\"}\n", device_path, hex);
    printf("[GPS] Receiver on %s configured: NAV-POSLLH + NAV-VELNED, 2 Hz\n", device_path);
}

void gps_get_info(gps_info_t * info)
{
    pthread_mutex_lock(&gps_info_mutex);
    *info = gps_info;
    pthread_mutex_unlock(&gps_info_mutex);
}

static void * thread_gps(void *arg)
{
    set_current_thread_affinity(1);
    _vars *v;

    printf("Entering %s\n",__FUNCTION__ );

    strgpstime=(char*)malloc(128);

    struct gps_data_t g_gpsdata;
    int ret;
    char receiver_configured = 0;

    while(1) {
        ret = gps_open(SERVER_NAME, SERVER_PORT, &g_gpsdata);
        if(ret == 0) break;
        fprintf(stderr, "[GPS] Can't connect to gpsd; retrying in 1s\n");
        sleep(1);
    }

    gps_stream(&g_gpsdata, WATCH_ENABLE | WATCH_JSON, NULL);

    while(1) {
        if(!gps_waiting(&g_gpsdata, 5000000)) {
            if(acquisition_debug_is_enabled()) fprintf(stderr, "[GPS] No gpsd data for 5s; keeping connection open\n");
            continue;
        }

        /* gps_read() consumes one JSON message (TPV, SKY, ...): drain them all to stay on the latest fix. */
        int read_result;
        gps_mask_t set_accum = 0;
        do {
            read_result = gps_read(&g_gpsdata, NULL, 0);
            set_accum |= g_gpsdata.set;
        } while(read_result != -1 && gps_waiting(&g_gpsdata, 0));
        g_gpsdata.set = set_accum;

        if(read_result == -1) {
            fprintf(stderr, "[GPS] Read error: %s; reconnecting\n", strerror(errno));
            gps_stream(&g_gpsdata, WATCH_DISABLE, NULL);
            gps_close(&g_gpsdata);
            while(gps_open(SERVER_NAME, SERVER_PORT, &g_gpsdata) != 0) {
                if(acquisition_debug_is_enabled()) fprintf(stderr, "[GPS] Reconnect failed; retrying in 1s\n");
                sleep(1);
            }
            gps_stream(&g_gpsdata, WATCH_ENABLE | WATCH_JSON, NULL);
            receiver_configured = 0;
            has_last_fix = 0;
            continue;
        }

        /* The device path is only known once gpsd has reported a fix from it. */
        if(!receiver_configured && g_gpsdata.dev.path[0] != '\0') {
            configure_ublox_receiver(&g_gpsdata, g_gpsdata.dev.path);
            receiver_configured = 1;
        }

        if(acquisition_debug_is_enabled()) {
            fprintf(stderr, "[GPS] read=%d set=0x%lx mode=%d lat=%.8f lon=%.8f speed=%.3f m/s alt=%.2f time=%lld.%09ld flags{latlon=%d speed=%d alt=%d time=%d}\n",
                    read_result, (unsigned long)g_gpsdata.set, g_gpsdata.fix.mode,
                    g_gpsdata.fix.latitude, g_gpsdata.fix.longitude, g_gpsdata.fix.speed,
                    g_gpsdata.fix.altMSL, (long long)g_gpsdata.fix.time.tv_sec,
                    g_gpsdata.fix.time.tv_nsec,
                    (g_gpsdata.set & LATLON_SET) != 0,
                    (g_gpsdata.set & SPEED_SET) != 0,
                    (g_gpsdata.set & ALTITUDE_SET) != 0,
                    (g_gpsdata.set & TIME_SET) != 0);
        }

        if (0 > g_gpsdata.fix.mode ||
            MODE_STR_NUM <= g_gpsdata.fix.mode) {
            g_gpsdata.fix.mode = 0;
        }
        pthread_mutex_lock(&gps_info_mutex);
        gps_info.available = 1;
        gps_info.mode = g_gpsdata.fix.mode;
        if(SATELLITE_SET == (SATELLITE_SET & g_gpsdata.set)) gps_info.satellites = g_gpsdata.satellites_used;
        /* Don't gate on LATLON_SET/SPEED_SET/ALTITUDE_SET: unreliable on this gpsd/receiver setup
         * (fields stay unset for many reports even though gpsmon shows fresh values every cycle). */
        gps_info.has_position = g_gpsdata.fix.mode >= MODE_2D && isfinite(g_gpsdata.fix.latitude) && isfinite(g_gpsdata.fix.longitude);
        if(gps_info.has_position) {
            static double seq_time_s, seq_latitude, seq_longitude;
            struct timespec mono_now;
            clock_gettime(CLOCK_MONOTONIC, &mono_now);
            double mono_s = mono_now.tv_sec + mono_now.tv_nsec / 1e9;
            bool time_valid = g_gpsdata.fix.time.tv_sec > 0;
            double fix_time_s = time_valid ? g_gpsdata.fix.time.tv_sec + g_gpsdata.fix.time.tv_nsec / 1e9 : mono_s;
            /* SKY/other reports re-deliver the last TPV: count a fix only when its time (or, without time, its position) changed. */
            bool fresh = time_valid ? fix_time_s != seq_time_s : (g_gpsdata.fix.latitude != seq_latitude || g_gpsdata.fix.longitude != seq_longitude);
            if(fresh) {
                seq_time_s = fix_time_s;
                seq_latitude = g_gpsdata.fix.latitude;
                seq_longitude = g_gpsdata.fix.longitude;
                gps_info.fix_seq++;
                gps_info.fix_time_s = fix_time_s;
                gps_info.fix_mono_s = mono_s;
            }
            gps_info.latitude = g_gpsdata.fix.latitude;
            gps_info.longitude = g_gpsdata.fix.longitude;
        }
        gps_info.has_speed = isfinite(g_gpsdata.fix.speed);
        if(gps_info.has_speed) gps_info.speed_kmh = g_gpsdata.fix.speed * 3.6;
        gps_info.has_altitude = g_gpsdata.fix.mode == MODE_3D && isfinite(g_gpsdata.fix.altMSL);
        if(gps_info.has_altitude) gps_info.altitude_m = g_gpsdata.fix.altMSL;

        if(acquisition_debug_is_enabled()) {
            fprintf(stderr, "[GPS] accepted: pos=%d lat=%.10f lon=%.10f speed=%d %.2f km/h alt=%d %.2f m\n",
                gps_info.has_position, gps_info.latitude, gps_info.longitude,
                gps_info.has_speed, gps_info.speed_kmh,
                gps_info.has_altitude, gps_info.altitude_m);
        }

        double position_speed_kmh = 0.0;
        bool has_position_speed = false;
        if(!gps_info.has_position) has_last_fix = 0;
        if(gps_info.has_position && TIME_SET == (TIME_SET & g_gpsdata.set) &&
           g_gpsdata.fix.time.tv_sec > 0) {
            double fix_time_sec = g_gpsdata.fix.time.tv_sec + g_gpsdata.fix.time.tv_nsec / 1e9;
            double dt = has_last_fix ? fix_time_sec - last_fix_time_sec : 0.0;
            if(has_last_fix) {
                if(dt >= GPS_POSITION_MIN_DT && dt <= GPS_POSITION_MAX_DT) {
                    double dist_km = haversine_km(last_fix_lat, last_fix_lon, gps_info.latitude, gps_info.longitude);
                    double speed_kmh = dist_km / (dt / 3600.0);
                    if(isfinite(speed_kmh) && speed_kmh <= GPS_POSITION_SPEED_MAX_KMH) {
                        has_position_speed = true;
                        position_speed_kmh = speed_kmh;
                    }
                }
            }
            if(!has_last_fix || dt < 0.0 || dt >= GPS_POSITION_MIN_DT) {
                last_fix_lat = gps_info.latitude;
                last_fix_lon = gps_info.longitude;
                last_fix_time_sec = fix_time_sec;
                has_last_fix = 1;
            }
        }
        pthread_mutex_unlock(&gps_info_mutex);

        if(has_position_speed) {
            v = get_var(VGPS2);
            v->value = position_speed_kmh;
            refresh_pid(v);
            acquisition_debug_log("GPS", v);
        }
        if(gps_info.has_speed)
        {
            v = get_var(VGPS);
            v->simulation_enabled = false;
            v->value = gps_info.speed_kmh;
            refresh_pid(v);
            acquisition_debug_log("GPS", v);
        }
        if(gps_info.has_position)
        {
            v = get_var(GPS_LAT);
            v->simulation_enabled = false;
            v->value = gps_info.latitude;
            refresh_pid(v);
            acquisition_debug_log("GPS", v);
            v = get_var(GPS_LONG);
            v->simulation_enabled = false;
            v->value = gps_info.longitude;
            refresh_pid(v);
            acquisition_debug_log("GPS", v);
        }
        if(gps_info.has_altitude)
        {
            v = get_var(GPS_ALT);
            v->simulation_enabled = false;
            v->value = gps_info.altitude_m;
            refresh_pid(v);
            acquisition_debug_log("GPS", v);
        }
        //printf("Fix mode: %s (%d) Time: ",mode_str[g_gpsdata.fix.mode], g_gpsdata.fix.mode);
        if (TIME_SET == (TIME_SET & g_gpsdata.set)) {
            // not 32 bit safe

            struct tm *datetime = localtime(&g_gpsdata.fix.time.tv_sec);
            char buffer[80];
            strftime(buffer,sizeof(buffer),"%Y-%m-%d\n%H:%M:%S",datetime);

            sprintf(strgpstime,"%s\n%s", buffer,mode_str[g_gpsdata.fix.mode]);
            gpsavailable=1;

            /* No RTC/NTP on this system: correct the local clock from GPS time whenever
             * it drifts noticeably, so recorded CSV filenames/timestamps stay accurate. */
            struct timespec system_time;
            clock_gettime(CLOCK_REALTIME, &system_time);
            double drift_sec = difftime(g_gpsdata.fix.time.tv_sec, system_time.tv_sec);
            if(fabs(drift_sec) > GPS_CLOCK_SYNC_THRESHOLD_SEC) {
                struct timespec gps_time = {.tv_sec = g_gpsdata.fix.time.tv_sec, .tv_nsec = g_gpsdata.fix.time.tv_nsec};
                if(clock_settime(CLOCK_REALTIME, &gps_time) == 0)
                    printf("[GPS] System clock synced from GPS (was off by %.1fs)\n", drift_sec);
                else
                    printf("[GPS] Failed to sync system clock from GPS: %s\n", strerror(errno));
            }

            if(g_gpsdata.fix.time.tv_sec - last_rtc_write_time >= GPS_RTC_WRITE_PERIOD_SEC) {
                write_rtc_from_time(g_gpsdata.fix.time.tv_sec);
                last_rtc_write_time = g_gpsdata.fix.time.tv_sec;
            }
        } else if(acquisition_debug_is_enabled()) {
            puts("n/a ");
        }
        if (isfinite(g_gpsdata.fix.latitude) &&
            isfinite(g_gpsdata.fix.longitude)) {
            // Display data from the GPS receiver if valid.
            //printf("Lat %.6f Lon %.6f\n",g_gpsdata.fix.latitude, g_gpsdata.fix.longitude);
        } else if(acquisition_debug_is_enabled()) {
            printf("Lat n/a Lon n/a\n");
        }
    }

    // Close gracefully...
    gps_stream(&g_gpsdata, WATCH_DISABLE, NULL);
    gps_close(&g_gpsdata);
    return NULL;
}

void start_thread_gps()
{

	pthread_create(&th_gps, NULL, (void *)thread_gps, NULL);
    pthread_detach(th_gps);
}