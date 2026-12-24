#ifndef TRIPMASTER_H
#define TRIPMASTER_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {TRIP_A = 0, TRIP_B, TRIP_COUNT} trip_id_t;

typedef struct {
    double distance_km;
    double moving_s;
    double total_s;
    double max_kmh;
} trip_t;

/* Loads the saved trips from path (NULL: $TRIPMASTER_FILE, then $HOME/.tripmaster.dat, then ./tripmaster.dat). */
void tripmaster_init(const char * path);

/* Distance comes from the ODO delta, or from the VSS integration while ODO is invalid; time only runs while one of them is valid. */
void tripmaster_step(uint64_t now_ms, bool odo_valid, double odo_km, bool vss_valid, double vss_kmh);

void tripmaster_reset(trip_id_t id);
const trip_t * tripmaster_get(trip_id_t id);
void tripmaster_save(void);

#ifdef __cplusplus
}
#endif

#endif
