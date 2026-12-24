#define _DEFAULT_SOURCE
#include "circuit.h"
#include <dirent.h>
#include <errno.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>

#define PATH_LEN 512
#define MAX_TRACKS 64
#define EARTH_RADIUS_M 6371000.0
#define GATE_HALF_WIDTH_M 40.0
#define GATE_DIR_M 15.0       /* distance to travel from the start before the direction of the line is known */
#define MIN_LAP_M 100.0
#define MIN_LAP_S 10.0
#define MIN_ROUTE_M 100.0
#define FINISH_RADIUS_M 15.0  /* a route also ends when this close to its last point, even without crossing the line */
#define OFF_TRACK_M 60.0
#define REF_SEARCH_BACK 3
#define REF_SEARCH_AHEAD 80
#define FILE_VERSION 1

typedef struct {
    double x;
    double y;
    double dx; /* unit direction of travel */
    double dy;
} gate_t;

typedef struct {
    track_kind_t kind;
    int number;
    double lat0;
    double lon0;
    double best;
    gate_t start;
    gate_t finish;
    int n;
} header_t;

typedef struct {
    track_info_t info;
    char path[PATH_LEN];
} entry_t;

static char data_dir[PATH_LEN - 64];
static entry_t entries[MAX_TRACKS];
static int entry_count;

/* Reference track: the saved best lap/run of the selected (or just recorded) track. */
static bool have_track;
static track_kind_t trk_kind;
static int trk_number;
static bool has_best;
static double best_s;
static gate_t start_gate;
static gate_t finish_gate;
static track_point_t ref_pts[CIRCUIT_MAX_POINTS];
static int ref_n;

static bool frame_ready;
static double lat0, lon0, cos_lat0;

static circuit_state_t state;
static track_point_t cur_pts[CIRCUIT_MAX_POINTS];
static int cur_n;
static track_point_t prev_pts[CIRCUIT_MAX_POINTS];
static int prev_n;
static bool has_prev_lap;
static double prev_lap_s;

static bool have_prev_fix;
static double prev_x, prev_y, prev_t;
static bool have_pos;
static double pos_x, pos_y;

static bool lap_active;
static bool gate_defined;
static double lap_start_t;
static double lap_start_mono_s;
static double lap_dist;
static int lap_no;
static int laps_done;
static int hint_best, hint_prev;
static int off_track;
static bool near_finish;
static double near_d, near_t, near_x, near_y;

static bool has_last;
static double last_s;
static bool live_prev_valid, live_best_valid;
static double live_prev, live_best;
static bool last_dprev_valid, last_dbest_valid;
static double last_dprev, last_dbest;
static circuit_msg_t msg;

static time_t session_time;
static char session_path[PATH_LEN];
static unsigned version;

static const char * kind_name(track_kind_t k)
{
    return k == TRACK_ROUTE ? "route" : "circuit";
}

static void set_origin(double lat, double lon)
{
    lat0 = lat;
    lon0 = lon;
    cos_lat0 = cos(lat * M_PI / 180.0);
}

static void to_xy(double lat, double lon, double * x, double * y)
{
    *x = (lon - lon0) * M_PI / 180.0 * EARTH_RADIUS_M * cos_lat0;
    *y = (lat - lat0) * M_PI / 180.0 * EARTH_RADIUS_M;
}

static gate_t make_gate(const track_point_t * from, const track_point_t * to, const track_point_t * at)
{
    double dx = to->x - from->x;
    double dy = to->y - from->y;
    double len = hypot(dx, dy);
    gate_t gate = {at->x, at->y, dx / len, dy / len};
    return gate;
}

/* True when the segment p0->p1 crosses the gate line in its direction of travel, close enough to the gate point. */
static bool gate_cross(const gate_t * gate, double x0, double y0, double x1, double y1, double * fraction)
{
    double s0 = (x0 - gate->x) * gate->dx + (y0 - gate->y) * gate->dy;
    double s1 = (x1 - gate->x) * gate->dx + (y1 - gate->y) * gate->dy;
    if(!(s0 < 0.0 && s1 >= 0.0)) return false;

    double f = -s0 / (s1 - s0);
    double cx = x0 + f * (x1 - x0) - gate->x;
    double cy = y0 + f * (y1 - y0) - gate->y;
    if(fabs(-cx * gate->dy + cy * gate->dx) > GATE_HALF_WIDTH_M) return false;

    *fraction = f;
    return true;
}

static double path_length(const track_point_t * pts, int n)
{
    double length = 0.0;
    for(int i = 1; i < n; i++) length += hypot(pts[i].x - pts[i - 1].x, pts[i].y - pts[i - 1].y);
    return length;
}

/* Time of the reference at the point of its polyline closest to (x, y); the search window follows the progress along the lap. */
static bool ref_time_at(const track_point_t * pts, int n, int * hint, double x, double y, double * t)
{
    int lo = *hint - REF_SEARCH_BACK;
    int hi = *hint + REF_SEARCH_AHEAD;
    if(lo < 0) lo = 0;
    if(hi > n - 2) hi = n - 2;
    if(lo > hi) return false;

    double best_d2 = INFINITY;
    double best_t = 0.0;
    int best_i = lo;
    for(int i = lo; i <= hi; i++) {
        double vx = pts[i + 1].x - pts[i].x;
        double vy = pts[i + 1].y - pts[i].y;
        double len2 = vx * vx + vy * vy;
        double u = len2 > 0.0 ? ((x - pts[i].x) * vx + (y - pts[i].y) * vy) / len2 : 0.0;
        if(u < 0.0) u = 0.0;
        if(u > 1.0) u = 1.0;
        double ex = pts[i].x + u * vx - x;
        double ey = pts[i].y + u * vy - y;
        double d2 = ex * ex + ey * ey;
        if(d2 < best_d2) {
            best_d2 = d2;
            best_i = i;
            best_t = pts[i].t + u * (pts[i + 1].t - pts[i].t);
        }
    }
    if(best_d2 > OFF_TRACK_M * OFF_TRACK_M) return false;

    *hint = best_i;
    *t = best_t;
    return true;
}

/* ---------- files ---------- */

static void track_path(char * out, size_t size, track_kind_t k, int number)
{
    snprintf(out, size, "%s/%s_%03d.trk", data_dir, kind_name(k), number);
}

static bool read_track(const char * path, header_t * h, track_point_t * pts)
{
    FILE * file = fopen(path, "r");
    if(file == NULL) return false;

    int file_version;
    char kind_text[16];
    bool ok = fscanf(file, "track %d kind %15s number %d origin %lf %lf best %lf start %lf %lf %lf %lf finish %lf %lf %lf %lf points %d",
                     &file_version, kind_text, &h->number, &h->lat0, &h->lon0, &h->best,
                     &h->start.x, &h->start.y, &h->start.dx, &h->start.dy,
                     &h->finish.x, &h->finish.y, &h->finish.dx, &h->finish.dy, &h->n) == 15;
    ok = ok && file_version == FILE_VERSION && h->number > 0 && h->n >= 0 && h->n <= CIRCUIT_MAX_POINTS &&
         (strcmp(kind_text, "circuit") == 0 || strcmp(kind_text, "route") == 0);
    if(ok) h->kind = strcmp(kind_text, "route") == 0 ? TRACK_ROUTE : TRACK_CIRCUIT;
    for(int i = 0; ok && pts != NULL && i < h->n; i++) {
        ok = fscanf(file, "%lf %lf %lf", &pts[i].x, &pts[i].y, &pts[i].t) == 3;
    }
    fclose(file);
    return ok;
}

static bool save_track(void)
{
    char path[PATH_LEN];
    char tmp_path[PATH_LEN + 8];
    track_path(path, sizeof(path), trk_kind, trk_number);
    snprintf(tmp_path, sizeof(tmp_path), "%s.tmp", path);

    FILE * file = fopen(tmp_path, "w");
    if(file == NULL) return false;

    fprintf(file, "track %d\nkind %s\nnumber %d\norigin %.9f %.9f\nbest %.3f\n", FILE_VERSION, kind_name(trk_kind), trk_number, lat0, lon0, best_s);
    fprintf(file, "start %.2f %.2f %.6f %.6f\n", start_gate.x, start_gate.y, start_gate.dx, start_gate.dy);
    fprintf(file, "finish %.2f %.2f %.6f %.6f\npoints %d\n", finish_gate.x, finish_gate.y, finish_gate.dx, finish_gate.dy, ref_n);
    for(int i = 0; i < ref_n; i++) fprintf(file, "%.2f %.2f %.3f\n", ref_pts[i].x, ref_pts[i].y, ref_pts[i].t);

    bool ok = fflush(file) == 0 && !ferror(file);
    ok = fclose(file) == 0 && ok;
    if(ok && rename(tmp_path, path) == 0) return true;
    remove(tmp_path);
    return false;
}

static int compare_entries(const void * a, const void * b)
{
    const entry_t * ea = a;
    const entry_t * eb = b;
    if(ea->info.kind != eb->info.kind) return (int)ea->info.kind - (int)eb->info.kind;
    return ea->info.number - eb->info.number;
}

static void scan_tracks(void)
{
    entry_count = 0;
    DIR * dir = opendir(data_dir);
    if(dir == NULL) return;

    struct dirent * item;
    while(entry_count < MAX_TRACKS && (item = readdir(dir)) != NULL) {
        size_t len = strlen(item->d_name);
        if(len <= 4 || strcmp(item->d_name + len - 4, ".trk") != 0) continue;

        entry_t * entry = &entries[entry_count];
        snprintf(entry->path, sizeof(entry->path), "%s/%s", data_dir, item->d_name);
        header_t header;
        if(!read_track(entry->path, &header, NULL)) continue;

        entry->info.kind = header.kind;
        entry->info.number = header.number;
        entry->info.has_best = header.best >= 0.0;
        entry->info.best_s = header.best;
        entry_count++;
    }
    closedir(dir);
    qsort(entries, (size_t)entry_count, sizeof(entries[0]), compare_entries);
}

static int next_number(track_kind_t k)
{
    int highest = 0;
    for(int i = 0; i < entry_count; i++) {
        if(entries[i].info.kind == k && entries[i].info.number > highest) highest = entries[i].info.number;
    }
    return highest + 1;
}

static void format_clock(char * out, size_t size)
{
    time_t now = time(NULL);
    struct tm local;
    localtime_r(&now, &local);
    strftime(out, size, "%Y-%m-%d %H:%M:%S", &local);
}

/* Circuits append to a timestamped session file, routes to a per-route history file. */
static void append_record(int index, double seconds)
{
    char path[PATH_LEN];
    if(trk_kind == TRACK_ROUTE) {
        snprintf(path, sizeof(path), "%s/route_%03d_runs.csv", data_dir, trk_number);
    }
    else {
        if(session_path[0] == '\0') {
            struct tm local;
            localtime_r(&session_time, &local);
            snprintf(session_path, sizeof(session_path), "%s/sessions/session_%04d%02d%02d_%02d%02d%02d_circuit_%03d.csv", data_dir,
                     local.tm_year + 1900, local.tm_mon + 1, local.tm_mday, local.tm_hour, local.tm_min, local.tm_sec, trk_number);
        }
        snprintf(path, sizeof(path), "%s", session_path);
    }

    FILE * file = fopen(path, "a");
    if(file == NULL) return;

    fseek(file, 0, SEEK_END);
    if(ftell(file) == 0) fprintf(file, "%s;seconds;time;timestamp;delta_prev;delta_best\n", trk_kind == TRACK_ROUTE ? "run" : "lap");

    char time_text[16];
    char stamp[24];
    char delta_prev_text[16] = "";
    char delta_best_text[16] = "";
    circuit_format_time(time_text, sizeof(time_text), seconds);
    format_clock(stamp, sizeof(stamp));
    if(last_dprev_valid) snprintf(delta_prev_text, sizeof(delta_prev_text), "%+.3f", last_dprev);
    if(last_dbest_valid) snprintf(delta_best_text, sizeof(delta_best_text), "%+.3f", last_dbest);
    fprintf(file, "%d;%.3f;%s;%s;%s;%s\n", index, seconds, time_text, stamp, delta_prev_text, delta_best_text);
    fclose(file);
}

/* ---------- engine ---------- */

static void reset_session(void)
{
    lap_active = false;
    gate_defined = false;
    lap_no = 0;
    laps_done = 0;
    cur_n = 0;
    prev_n = 0;
    has_prev_lap = false;
    has_last = false;
    live_prev_valid = false;
    live_best_valid = false;
    last_dprev_valid = false;
    last_dbest_valid = false;
    have_prev_fix = false;
    have_pos = false;
    msg = CIRCUIT_MSG_NONE;
    session_path[0] = '\0';
    session_time = time(NULL);
    version++;
}

void circuit_init(const char * dir)
{
    const char * env_dir = getenv("CIRCUIT_DIR");
    const char * home = getenv("HOME");
    if(dir != NULL) snprintf(data_dir, sizeof(data_dir), "%s", dir);
    else if(env_dir != NULL && env_dir[0] != '\0') snprintf(data_dir, sizeof(data_dir), "%s", env_dir);
    else if(home != NULL && home[0] != '\0') snprintf(data_dir, sizeof(data_dir), "%s/.dash_circuit", home);
    else snprintf(data_dir, sizeof(data_dir), "circuit_data");

    char sessions_dir[PATH_LEN];
    snprintf(sessions_dir, sizeof(sessions_dir), "%s/sessions", data_dir);
    if(mkdir(data_dir, 0755) != 0 && errno != EEXIST) return;
    if(mkdir(sessions_dir, 0755) != 0 && errno != EEXIST) return;

    have_track = false;
    ref_n = 0;
    frame_ready = false;
    state = CIRCUIT_IDLE;
    reset_session();
    scan_tracks();
}

int circuit_count(void)
{
    return entry_count;
}

bool circuit_info(int index, track_info_t * info)
{
    if(index < 0 || index >= entry_count) return false;
    *info = entries[index].info;
    return true;
}

bool circuit_select(int index)
{
    if(index < 0 || index >= entry_count) return false;

    header_t header;
    if(!read_track(entries[index].path, &header, ref_pts)) return false;

    trk_kind = header.kind;
    trk_number = header.number;
    best_s = header.best;
    has_best = header.best >= 0.0;
    start_gate = header.start;
    finish_gate = header.finish;
    ref_n = header.n;
    set_origin(header.lat0, header.lon0);
    frame_ready = true;
    have_track = true;
    state = CIRCUIT_IDLE;
    reset_session();
    return true;
}

void circuit_deselect(void)
{
    have_track = false;
    ref_n = 0;
    frame_ready = false;
    state = CIRCUIT_IDLE;
    reset_session();
}

void circuit_start(void)
{
    if(!have_track || state != CIRCUIT_IDLE) return;
    reset_session();
    state = CIRCUIT_ARMED;
}

void circuit_new(track_kind_t k)
{
    circuit_deselect();
    trk_kind = k;
    trk_number = 0;
    has_best = false;
    state = k == TRACK_CIRCUIT ? CIRCUIT_REC_CIRCUIT : CIRCUIT_REC_ROUTE;
}

void circuit_stop(void)
{
    bool recording = state == CIRCUIT_REC_CIRCUIT || state == CIRCUIT_REC_ROUTE;
    state = CIRCUIT_IDLE;
    if(recording) circuit_deselect();
    else reset_session();
}

static void push_point(double x, double y, double t)
{
    if(cur_n >= CIRCUIT_MAX_POINTS) return;
    if(cur_n > 0) lap_dist += hypot(x - cur_pts[cur_n - 1].x, y - cur_pts[cur_n - 1].y);
    cur_pts[cur_n].x = x;
    cur_pts[cur_n].y = y;
    cur_pts[cur_n].t = t;
    cur_n++;
}

/* t_start is when the line was crossed, interpolated between two fixes: the live timer is anchored to that moment. */
static void begin_lap(double t_start, double x, double y, const circuit_fix_t * fix)
{
    lap_active = true;
    lap_start_t = t_start;
    lap_start_mono_s = fix->mono_s - (fix->time_s - t_start);
    cur_n = 0;
    lap_dist = 0.0;
    hint_best = 0;
    hint_prev = 0;
    off_track = 0;
    near_finish = false;
    live_prev_valid = false;
    live_best_valid = false;
    push_point(x, y, 0.0);
}

static void update_live(double x, double y, double elapsed)
{
    double ref_t;
    live_best_valid = has_best && ref_time_at(ref_pts, ref_n, &hint_best, x, y, &ref_t);
    if(live_best_valid) live_best = elapsed - ref_t;
    else if(has_best && trk_kind == TRACK_ROUTE) off_track++;

    live_prev_valid = has_prev_lap && ref_time_at(prev_pts, prev_n, &hint_prev, x, y, &ref_t);
    if(live_prev_valid) live_prev = elapsed - ref_t;
}

static void finish_lap(double t_cross, double x_cross, double y_cross, double x, double y, const circuit_fix_t * fix)
{
    double lap_time = t_cross - lap_start_t;
    bool new_circuit = state == CIRCUIT_REC_CIRCUIT;

    if(trk_kind == TRACK_ROUTE && off_track * 10 > cur_n) {
        msg = CIRCUIT_MSG_ROUTE_REJECTED;
        state = CIRCUIT_ARMED;
        lap_active = false;
        live_prev_valid = false;
        live_best_valid = false;
        return;
    }

    if(new_circuit) {
        trk_number = next_number(TRACK_CIRCUIT);
        has_best = false;
        finish_gate = start_gate;
        have_track = true;
        state = CIRCUIT_RUNNING;
        lap_no = 1;
    }

    has_last = true;
    last_s = lap_time;
    last_dprev_valid = has_prev_lap;
    last_dprev = lap_time - prev_lap_s;
    last_dbest_valid = has_best;
    last_dbest = lap_time - best_s;
    laps_done++;
    append_record(trk_kind == TRACK_CIRCUIT ? lap_no : laps_done, lap_time);

    memcpy(prev_pts, cur_pts, (size_t)cur_n * sizeof(cur_pts[0]));
    prev_n = cur_n;
    prev_lap_s = lap_time;
    has_prev_lap = true;

    if(!has_best || lap_time < best_s) {
        best_s = lap_time;
        has_best = true;
        memcpy(ref_pts, cur_pts, (size_t)cur_n * sizeof(cur_pts[0]));
        ref_n = cur_n;
        if(save_track()) scan_tracks();
    }

    msg = new_circuit ? CIRCUIT_MSG_CIRCUIT_SAVED : (trk_kind == TRACK_ROUTE ? CIRCUIT_MSG_ROUTE_RECORDED : CIRCUIT_MSG_NONE);
    live_prev_valid = false;
    live_best_valid = false;
    if(trk_kind == TRACK_CIRCUIT) {
        lap_no++;
        begin_lap(t_cross, x_cross, y_cross, fix);
        push_point(x, y, fix->time_s - t_cross);
    }
    else {
        state = CIRCUIT_ARMED;
        lap_active = false;
    }
}

static void feed_armed(double x, double y, const circuit_fix_t * fix)
{
    double f;
    if(!have_prev_fix || !gate_cross(&start_gate, prev_x, prev_y, x, y, &f)) return;

    double t_cross = prev_t + f * (fix->time_s - prev_t);
    begin_lap(t_cross, prev_x + f * (x - prev_x), prev_y + f * (y - prev_y), fix);
    push_point(x, y, fix->time_s - t_cross);
    state = CIRCUIT_RUNNING;
    lap_no = 1;
    msg = CIRCUIT_MSG_NONE;
}

static void feed_lap(double x, double y, const circuit_fix_t * fix)
{
    if(!lap_active) {
        begin_lap(fix->time_s, x, y, fix);
        return;
    }

    double elapsed = fix->time_s - lap_start_t;
    if(state == CIRCUIT_REC_CIRCUIT && !gate_defined) {
        push_point(x, y, elapsed);
        if(hypot(x - cur_pts[0].x, y - cur_pts[0].y) >= GATE_DIR_M) {
            start_gate = make_gate(&cur_pts[0], &cur_pts[cur_n - 1], &cur_pts[0]);
            gate_defined = true;
        }
        return;
    }

    const gate_t * gate = trk_kind == TRACK_ROUTE ? &finish_gate : &start_gate;
    double f = 0.0;
    bool crossed = have_prev_fix && gate_cross(gate, prev_x, prev_y, x, y, &f);
    double t_cross = prev_t + f * (fix->time_s - prev_t);
    double x_cross = prev_x + f * (x - prev_x);
    double y_cross = prev_y + f * (y - prev_y);
    if(!crossed && trk_kind == TRACK_ROUTE) {
        /* Without crossing the end line, arriving (no longer getting closer) within the radius ends the run at the closest fix. */
        double d = hypot(x - finish_gate.x, y - finish_gate.y);
        if(d <= FINISH_RADIUS_M && (!near_finish || d < near_d - 0.5)) {
            near_finish = true;
            near_d = d;
            near_t = fix->time_s;
            near_x = x;
            near_y = y;
        }
        else if(near_finish) {
            crossed = true;
            t_cross = near_t;
            x_cross = near_x;
            y_cross = near_y;
        }
    }
    if(crossed) {
        if(trk_kind == TRACK_ROUTE) crossed = lap_dist >= 0.5 * path_length(ref_pts, ref_n);
        else crossed = lap_dist >= MIN_LAP_M && elapsed >= MIN_LAP_S;
    }

    if(crossed) {
        push_point(x_cross, y_cross, t_cross - lap_start_t);
        finish_lap(t_cross, x_cross, y_cross, x, y, fix);
        return;
    }

    push_point(x, y, elapsed);
    update_live(x, y, elapsed);
}

static void feed_rec_route(double x, double y, const circuit_fix_t * fix)
{
    if(!lap_active) begin_lap(fix->time_s, x, y, fix);
    else push_point(x, y, fix->time_s - lap_start_t);
}

void circuit_feed(const circuit_fix_t * fix)
{
    if(state == CIRCUIT_IDLE && !have_track) return;
    if(!frame_ready) {
        set_origin(fix->lat, fix->lon);
        frame_ready = true;
    }
    if(have_prev_fix && fix->time_s <= prev_t) return;

    double x, y;
    to_xy(fix->lat, fix->lon, &x, &y);
    switch(state) {
        case CIRCUIT_ARMED:
            feed_armed(x, y, fix);
            break;
        case CIRCUIT_RUNNING:
        case CIRCUIT_REC_CIRCUIT:
            feed_lap(x, y, fix);
            break;
        case CIRCUIT_REC_ROUTE:
            feed_rec_route(x, y, fix);
            break;
        case CIRCUIT_IDLE:
            break;
    }

    pos_x = x;
    pos_y = y;
    have_pos = true;
    prev_x = x;
    prev_y = y;
    prev_t = fix->time_s;
    have_prev_fix = true;
    version++;
}

circuit_msg_t circuit_finish_route(void)
{
    if(state != CIRCUIT_REC_ROUTE) return CIRCUIT_MSG_NONE;

    int first = -1;
    int last = -1;
    for(int i = 1; i < cur_n && first < 0; i++) {
        if(hypot(cur_pts[i].x - cur_pts[0].x, cur_pts[i].y - cur_pts[0].y) >= GATE_DIR_M) first = i;
    }
    for(int i = cur_n - 2; i >= 0 && last < 0; i--) {
        if(hypot(cur_pts[cur_n - 1].x - cur_pts[i].x, cur_pts[cur_n - 1].y - cur_pts[i].y) >= GATE_DIR_M) last = i;
    }
    if(first < 0 || last < 0 || lap_dist < MIN_ROUTE_M) {
        circuit_stop();
        return CIRCUIT_MSG_ROUTE_TOO_SHORT;
    }

    const track_point_t * end = &cur_pts[cur_n - 1];
    start_gate = make_gate(&cur_pts[0], &cur_pts[first], &cur_pts[0]);
    finish_gate = make_gate(&cur_pts[last], end, end);
    trk_kind = TRACK_ROUTE;
    trk_number = next_number(TRACK_ROUTE);
    best_s = end->t;
    has_best = true;
    memcpy(ref_pts, cur_pts, (size_t)cur_n * sizeof(cur_pts[0]));
    ref_n = cur_n;
    have_track = true;
    if(save_track()) scan_tracks();

    last_dprev_valid = false;
    last_dbest_valid = false;
    append_record(1, best_s);
    state = CIRCUIT_IDLE;
    reset_session();
    return CIRCUIT_MSG_ROUTE_SAVED;
}

/* ---------- accessors ---------- */

void circuit_get_status(circuit_status_t * status)
{
    status->state = state;
    status->kind = trk_kind;
    status->number = trk_number;
    status->lap = lap_no;
    status->laps_done = laps_done;
    status->has_last = has_last;
    status->last_s = last_s;
    status->has_best = has_best;
    status->best_s = best_s;
    status->has_delta_prev = live_prev_valid;
    status->delta_prev_s = live_prev;
    status->has_delta_best = live_best_valid;
    status->delta_best_s = live_best;
    status->has_last_delta_prev = last_dprev_valid;
    status->last_delta_prev_s = last_dprev;
    status->has_last_delta_best = last_dbest_valid;
    status->last_delta_best_s = last_dbest;
    status->msg = msg;
}

double circuit_elapsed_s(double mono_now_s)
{
    if(lap_active && state != CIRCUIT_IDLE && state != CIRCUIT_ARMED) {
        double elapsed = mono_now_s - lap_start_mono_s;
        return elapsed > 0.0 ? elapsed : 0.0;
    }
    if(state == CIRCUIT_ARMED && has_last) return last_s;
    return 0.0;
}

const track_point_t * circuit_reference(int * count)
{
    *count = ref_n;
    return ref_pts;
}

const track_point_t * circuit_trace(int * count)
{
    *count = cur_n;
    return cur_pts;
}

bool circuit_position(double * x, double * y)
{
    if(!have_pos) return false;
    *x = pos_x;
    *y = pos_y;
    return true;
}

unsigned circuit_version(void)
{
    return version;
}

void circuit_format_time(char * out, size_t size, double seconds)
{
    if(seconds < 0.0) seconds = 0.0;
    long tenths = (long)(seconds * 10.0 + 1e-6);
    snprintf(out, size, "%ld:%02ld.%ld", tenths / 600, tenths / 10 % 60, tenths % 10);
}
