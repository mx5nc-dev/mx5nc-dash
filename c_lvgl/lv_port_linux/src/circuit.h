#ifndef CIRCUIT_H
#define CIRCUIT_H

#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

#define CIRCUIT_MAX_POINTS 4000

typedef enum {TRACK_CIRCUIT = 0, TRACK_ROUTE} track_kind_t;

/* Position in meters (east, north) from the track origin, t in seconds from the start of the lap/run. */
typedef struct {
    double x;
    double y;
    double t;
} track_point_t;

typedef struct {
    track_kind_t kind;
    int number;
    bool has_best;
    double best_s;
} track_info_t;

typedef enum {
    CIRCUIT_IDLE,        /* menu: a track may be selected for preview */
    CIRCUIT_ARMED,       /* waiting to cross the start line */
    CIRCUIT_RUNNING,     /* lap / run in progress on a saved track */
    CIRCUIT_REC_CIRCUIT, /* first lap of a new circuit */
    CIRCUIT_REC_ROUTE    /* recording a new route */
} circuit_state_t;

typedef enum {
    CIRCUIT_MSG_NONE,
    CIRCUIT_MSG_CIRCUIT_SAVED,
    CIRCUIT_MSG_ROUTE_SAVED,
    CIRCUIT_MSG_ROUTE_RECORDED,
    CIRCUIT_MSG_ROUTE_REJECTED,
    CIRCUIT_MSG_ROUTE_TOO_SHORT
} circuit_msg_t;

typedef struct {
    double lat;
    double lon;
    double time_s;  /* GPS time of the fix */
    double mono_s;  /* CLOCK_MONOTONIC when the fix was read, to drive the live timer between fixes */
} circuit_fix_t;

typedef struct {
    circuit_state_t state;
    track_kind_t kind;
    int number;           /* 0 while a new track is being recorded */
    int lap;              /* current lap (1-based), circuits only */
    int laps_done;
    bool has_last;
    double last_s;
    bool has_best;
    double best_s;
    bool has_delta_prev;  /* live gap to the previous lap, positive = slower */
    double delta_prev_s;
    bool has_delta_best;
    double delta_best_s;
    bool has_last_delta_prev; /* gaps of the last finished lap */
    double last_delta_prev_s;
    bool has_last_delta_best;
    double last_delta_best_s;
    circuit_msg_t msg;
} circuit_status_t;

/* dir: data directory (NULL: $CIRCUIT_DIR, then $HOME/.dash_circuit, then ./circuit_data). */
void circuit_init(const char * dir);

int circuit_count(void);
bool circuit_info(int index, track_info_t * info);
/* Loads the saved track as reference (state IDLE) so it can be previewed. */
bool circuit_select(int index);
void circuit_deselect(void);
/* Starts a session on the selected track: waits for the start line. */
void circuit_start(void);
void circuit_new(track_kind_t kind);
/* Back to the menu; an unfinished new track is dropped. */
void circuit_stop(void);
/* Ends the recording of a new route and saves it. */
circuit_msg_t circuit_finish_route(void);

void circuit_feed(const circuit_fix_t * fix);

void circuit_get_status(circuit_status_t * status);
double circuit_elapsed_s(double mono_now_s);
const track_point_t * circuit_reference(int * count);
const track_point_t * circuit_trace(int * count);
bool circuit_position(double * x, double * y);
/* Changes whenever the reference, the trace or the position changed. */
unsigned circuit_version(void);

void circuit_format_time(char * out, size_t size, double seconds);

#ifdef __cplusplus
}
#endif

#endif
