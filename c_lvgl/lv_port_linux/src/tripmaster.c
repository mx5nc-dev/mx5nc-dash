#include "tripmaster.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MOVING_KMH 3.0
#define MAX_STEP_S 1.0 /* a longer gap means the caller stalled: do not credit it */
#define SAVE_PERIOD_MS 10000
#define FILE_HEADER "tripmaster 1"

static trip_t trips[TRIP_COUNT];
static char file_path[512];
static bool dirty;
static bool have_last_ms;
static uint64_t last_ms;
static uint64_t last_save_ms;
static bool have_last_odo;
static double last_odo_km;

static bool trip_is_valid(const trip_t * trip)
{
    return isfinite(trip->distance_km) && trip->distance_km >= 0 && isfinite(trip->moving_s) && trip->moving_s >= 0 &&
           isfinite(trip->total_s) && trip->total_s >= 0 && isfinite(trip->max_kmh) && trip->max_kmh >= 0;
}

static void load(void)
{
    FILE * file = fopen(file_path, "r");
    if(file == NULL) return;

    char header[32];
    trip_t loaded[TRIP_COUNT];
    bool ok = fgets(header, sizeof(header), file) != NULL && strncmp(header, FILE_HEADER, strlen(FILE_HEADER)) == 0;
    for(int i = 0; ok && i < TRIP_COUNT; i++) {
        int id;
        ok = fscanf(file, "%d %lf %lf %lf %lf", &id, &loaded[i].distance_km, &loaded[i].moving_s, &loaded[i].total_s, &loaded[i].max_kmh) == 5 &&
             id == i && trip_is_valid(&loaded[i]);
    }
    fclose(file);

    if(ok) memcpy(trips, loaded, sizeof(trips));
}

void tripmaster_init(const char * path)
{
    const char * home = getenv("HOME");
    const char * env_path = getenv("TRIPMASTER_FILE");

    if(path != NULL) snprintf(file_path, sizeof(file_path), "%s", path);
    else if(env_path != NULL && env_path[0] != '\0') snprintf(file_path, sizeof(file_path), "%s", env_path);
    else if(home != NULL && home[0] != '\0') snprintf(file_path, sizeof(file_path), "%s/.tripmaster.dat", home);
    else snprintf(file_path, sizeof(file_path), "tripmaster.dat");

    memset(trips, 0, sizeof(trips));
    dirty = false;
    have_last_ms = false;
    have_last_odo = false;
    last_save_ms = 0;
    load();
}

void tripmaster_save(void)
{
    char tmp_path[sizeof(file_path) + 8];
    snprintf(tmp_path, sizeof(tmp_path), "%s.tmp", file_path);

    FILE * file = fopen(tmp_path, "w");
    if(file == NULL) return;

    fprintf(file, "%s\n", FILE_HEADER);
    for(int i = 0; i < TRIP_COUNT; i++) {
        fprintf(file, "%d %.6f %.1f %.1f %.1f\n", i, trips[i].distance_km, trips[i].moving_s, trips[i].total_s, trips[i].max_kmh);
    }
    bool ok = fflush(file) == 0 && !ferror(file);
    ok = fclose(file) == 0 && ok;

    if(ok && rename(tmp_path, file_path) == 0) dirty = false;
    else remove(tmp_path);
}

void tripmaster_step(uint64_t now_ms, bool odo_valid, double odo_km, bool vss_valid, double vss_kmh)
{
    double dt = have_last_ms && now_ms > last_ms ? (double)(now_ms - last_ms) / 1000.0 : 0.0;
    if(dt > MAX_STEP_S) dt = 0.0;
    last_ms = now_ms;
    have_last_ms = true;

    double delta_km = 0.0;
    if(odo_valid) {
        if(have_last_odo && odo_km >= last_odo_km) delta_km = odo_km - last_odo_km;
        last_odo_km = odo_km;
        have_last_odo = true;
    }
    else {
        have_last_odo = false;
        if(vss_valid) delta_km = vss_kmh * dt / 3600.0;
    }

    if(!odo_valid && !vss_valid) dt = 0.0;

    bool moving = vss_valid ? vss_kmh > MOVING_KMH : delta_km > 0.0;
    for(int i = 0; i < TRIP_COUNT; i++) {
        trips[i].distance_km += delta_km;
        trips[i].total_s += dt;
        if(moving) trips[i].moving_s += dt;
        if(vss_valid && vss_kmh > trips[i].max_kmh) trips[i].max_kmh = vss_kmh;
    }

    /* Idle time alone does not mark the trips dirty, to spare the SD card. */
    if(delta_km > 0.0 || moving) dirty = true;
    if(dirty && now_ms - last_save_ms >= SAVE_PERIOD_MS) {
        last_save_ms = now_ms;
        tripmaster_save();
    }
}

void tripmaster_reset(trip_id_t id)
{
    if((unsigned)id >= TRIP_COUNT) return;
    memset(&trips[id], 0, sizeof(trips[id]));
    tripmaster_save();
}

const trip_t * tripmaster_get(trip_id_t id)
{
    return &trips[id];
}
