#ifndef thread_gps_h
#define thread_gps_h

#ifdef __cplusplus
extern "C" {
#endif

/*********************
 *      INCLUDES
 *********************/


/*********************
 *      DEFINES
 *********************/

/**********************
 *      TYPEDEFS
 **********************/
typedef struct {
	int available;
	int mode;
	int satellites;
	int has_position;
	int has_speed;
	int has_altitude;
	double latitude;
	double longitude;
	double speed_kmh;
	double altitude_m;
	/* fix_seq increments once per new position fix; fix_time_s is the GPS time of that fix, fix_mono_s the CLOCK_MONOTONIC time when it was read. */
	unsigned fix_seq;
	double fix_time_s;
	double fix_mono_s;
} gps_info_t;

/**********************
 * GLOBAL PROTOTYPES
 **********************/
void start_thread_gps();
void gps_get_info(gps_info_t * info);

extern char *strgpstime;
extern char gpsavailable;

/**********************
 *      MACROS
 **********************/

#ifdef __cplusplus
} /*extern "C"*/
#endif

#endif /*LV_dash_H*/
