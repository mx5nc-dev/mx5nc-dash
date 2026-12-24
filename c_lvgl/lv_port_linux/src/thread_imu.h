#ifndef THREAD_IMU_H
#define THREAD_IMU_H

#ifdef __cplusplus
extern "C" {
#endif

/*********************
 *      INCLUDES
 *********************/
#include <stdint.h>

/*********************
 *      DEFINES
 *********************/
#define IMU_DATA_TIMEOUT_MS 1000

/**********************
 *      TYPEDEFS
 **********************/
typedef enum {IMU_CALIB_NONE = 0, IMU_CALIB_RUNNING, IMU_CALIB_DONE, IMU_CALIB_FAILED} imu_calibration_state_t;

typedef struct {
    int available;          /* at least one valid frame received */
    uint64_t last_update_ms; /* CLOCK_MONOTONIC */
    double acc_g[3];        /* X, Y, Z, after mounting calibration */
    double gyro_dps[3];     /* X, Y, Z, after mounting calibration */
    double angle_deg[3];    /* roll, pitch, yaw, relative to the calibrated position */
    double temperature_c;
    imu_calibration_state_t calibration_state;
} imu_info_t;

/**********************
 * GLOBAL PROTOTYPES
 **********************/
void start_thread_imu();
void imu_get_info(imu_info_t * info);
uint64_t imu_now_ms(void);
/* Averages the next samples (car stationary) and stores them as the new reference position. */
void imu_request_calibration(void);

/**********************
 *      MACROS
 **********************/

#ifdef __cplusplus
} /*extern "C"*/
#endif

#endif /* THREAD_IMU_H */
