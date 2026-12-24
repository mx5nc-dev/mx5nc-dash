#define _GNU_SOURCE
#include <pthread.h>
#include "thread_affinity.h"

#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <math.h>
#include <unistd.h>
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <termios.h>
#include <time.h>

#include "thread_imu.h"
#include "thread_serial.h"
#include "vars.h"

#define IMU_PORTNAME "/dev/ttyAccelero"
#define IMU_BAUD_PROBE_MS 1500
#define IMU_CALIBRATION_FILE "/data/imu_calibration.txt"
#define IMU_CALIBRATION_SAMPLES 20
#define IMU_CALIBRATION_TIMEOUT_MS 5000

/* WT901C factory default is 9600, but the rate is user-configurable (WitMotion software). */
static const struct { speed_t speed; int value; } imu_baudrates[] = {
    {B9600, 9600}, {B115200, 115200}, {B230400, 230400}, {B460800, 460800}, {B921600, 921600}, {B19200, 19200}, {B38400, 38400}, {B57600, 57600}
};
#define IMU_NB_BAUDRATES ((int)(sizeof(imu_baudrates) / sizeof(imu_baudrates[0])))

/* WitMotion protocol: 0x55, type, 4 x int16 little-endian, checksum (sum of the first 10 bytes). */
#define WIT_FRAME_LEN 11
#define WIT_HEADER 0x55
#define WIT_TYPE_ACC 0x51
#define WIT_TYPE_GYRO 0x52
#define WIT_TYPE_ANGLE 0x53

pthread_t th_imu;

static imu_info_t imu_info;
static pthread_mutex_t imu_info_mutex = PTHREAD_MUTEX_INITIALIZER;

/* Mounting correction: rotation bringing the measured gravity onto +Z, plus angle offsets and gyro bias. */
static struct {
    double rotation[3][3];
    double angle_offset_deg[3];
    double gyro_bias_dps[3];
} calibration = {.rotation = {{1, 0, 0}, {0, 1, 0}, {0, 0, 1}}};

static struct {
    uint64_t start_ms;
    int n_acc, n_gyro, n_angle;
    double acc_sum[3], gyro_sum[3], angle_sin[3], angle_cos[3];
} calib_acc;

static double wrap_deg(double angle)
{
    while(angle > 180.0) angle -= 360.0;
    while(angle < -180.0) angle += 360.0;
    return angle;
}

static void rotate(const double r[3][3], const double in[3], double out[3])
{
    for(int i = 0; i < 3; i++) out[i] = r[i][0] * in[0] + r[i][1] * in[1] + r[i][2] * in[2];
}

static void load_calibration(void)
{
    FILE * file = fopen(IMU_CALIBRATION_FILE, "r");
    if(file == NULL) {
        printf("[IMU] No calibration file %s, using raw sensor axes\n", IMU_CALIBRATION_FILE);
        return;
    }
    double r[3][3], a[3], g[3];
    int count = fscanf(file, "rotation %lf %lf %lf %lf %lf %lf %lf %lf %lf\nangle_offset %lf %lf %lf\ngyro_bias %lf %lf %lf",
                       &r[0][0], &r[0][1], &r[0][2], &r[1][0], &r[1][1], &r[1][2], &r[2][0], &r[2][1], &r[2][2],
                       &a[0], &a[1], &a[2], &g[0], &g[1], &g[2]);
    fclose(file);
    if(count != 15) {
        fprintf(stderr, "[IMU] Invalid calibration file %s, ignored\n", IMU_CALIBRATION_FILE);
        return;
    }
    memcpy(calibration.rotation, r, sizeof(r));
    memcpy(calibration.angle_offset_deg, a, sizeof(a));
    memcpy(calibration.gyro_bias_dps, g, sizeof(g));
    imu_info.calibration_state = IMU_CALIB_DONE;
    printf("[IMU] Calibration loaded from %s\n", IMU_CALIBRATION_FILE);
}

static void save_calibration(void)
{
    FILE * file = fopen(IMU_CALIBRATION_FILE, "w");
    if(file == NULL) {
        fprintf(stderr, "[IMU] Can't save calibration to %s: %s\n", IMU_CALIBRATION_FILE, strerror(errno));
        return;
    }
    const double (*r)[3] = calibration.rotation;
    fprintf(file, "rotation %.9f %.9f %.9f %.9f %.9f %.9f %.9f %.9f %.9f\n", r[0][0], r[0][1], r[0][2], r[1][0], r[1][1], r[1][2], r[2][0], r[2][1], r[2][2]);
    fprintf(file, "angle_offset %.6f %.6f %.6f\n", calibration.angle_offset_deg[0], calibration.angle_offset_deg[1], calibration.angle_offset_deg[2]);
    fprintf(file, "gyro_bias %.6f %.6f %.6f\n", calibration.gyro_bias_dps[0], calibration.gyro_bias_dps[1], calibration.gyro_bias_dps[2]);
    fclose(file);
}

/* Rodrigues rotation taking the unit vector g onto +Z. */
static void rotation_to_z(const double g[3], double r[3][3])
{
    double v[3] = {g[1], -g[0], 0.0}; /* g x Z */
    double c = g[2];
    double s2 = v[0] * v[0] + v[1] * v[1];
    if(s2 < 1e-12) {
        double sign = c >= 0.0 ? 1.0 : -1.0;
        double flip[3][3] = {{1, 0, 0}, {0, sign, 0}, {0, 0, sign}};
        memcpy(r, flip, sizeof(flip));
        return;
    }
    double k = (1.0 - c) / s2;
    double vx[3][3] = {{0, -v[2], v[1]}, {v[2], 0, -v[0]}, {-v[1], v[0], 0}};
    for(int i = 0; i < 3; i++)
        for(int j = 0; j < 3; j++) {
            double vx2 = 0.0;
            for(int m = 0; m < 3; m++) vx2 += vx[i][m] * vx[m][j];
            r[i][j] = (i == j ? 1.0 : 0.0) + vx[i][j] + k * vx2;
        }
}

static void finish_calibration(void)
{
    double g[3];
    for(int i = 0; i < 3; i++) g[i] = calib_acc.acc_sum[i] / calib_acc.n_acc;
    double norm = sqrt(g[0] * g[0] + g[1] * g[1] + g[2] * g[2]);
    if(norm < 0.5 || norm > 1.5) {
        fprintf(stderr, "[IMU] Calibration rejected: |acc|=%.2f g, the car must be stationary\n", norm);
        imu_info.calibration_state = IMU_CALIB_FAILED;
        return;
    }
    for(int i = 0; i < 3; i++) g[i] /= norm;
    rotation_to_z(g, calibration.rotation);
    for(int i = 0; i < 3; i++) {
        calibration.gyro_bias_dps[i] = calib_acc.gyro_sum[i] / calib_acc.n_gyro;
        calibration.angle_offset_deg[i] = atan2(calib_acc.angle_sin[i], calib_acc.angle_cos[i]) * 180.0 / M_PI;
    }
    save_calibration();
    imu_info.calibration_state = IMU_CALIB_DONE;
    printf("[IMU] Calibration done: offsets roll=%.2f pitch=%.2f yaw=%.2f, gyro bias %.2f %.2f %.2f dps\n",
           calibration.angle_offset_deg[0], calibration.angle_offset_deg[1], calibration.angle_offset_deg[2],
           calibration.gyro_bias_dps[0], calibration.gyro_bias_dps[1], calibration.gyro_bias_dps[2]);
}

void imu_request_calibration(void)
{
    pthread_mutex_lock(&imu_info_mutex);
    memset(&calib_acc, 0, sizeof(calib_acc));
    calib_acc.start_ms = imu_now_ms();
    imu_info.calibration_state = IMU_CALIB_RUNNING;
    pthread_mutex_unlock(&imu_info_mutex);
    printf("[IMU] Calibration requested\n");
}

static void publish_var(int id, double value)
{
    _vars * v = vars[id];
    v->simulation_enabled = false;
    v->value = value;
    refresh_pid(v);
}

uint64_t imu_now_ms(void)
{
    struct timespec spec;
    clock_gettime(CLOCK_MONOTONIC, &spec);
    return (uint64_t)spec.tv_sec * 1000 + spec.tv_nsec / 1000000;
}

void imu_get_info(imu_info_t * info)
{
    pthread_mutex_lock(&imu_info_mutex);
    /* Also checked here since process_frame() never runs when the IMU sends nothing. */
    if(imu_info.calibration_state == IMU_CALIB_RUNNING && imu_now_ms() - calib_acc.start_ms > IMU_CALIBRATION_TIMEOUT_MS)
        imu_info.calibration_state = IMU_CALIB_FAILED;
    *info = imu_info;
    pthread_mutex_unlock(&imu_info_mutex);
}

static void process_frame(const uint8_t * frame)
{
    int16_t d[4];
    double raw[3];
    for(int i = 0; i < 4; i++) d[i] = (int16_t)(frame[2 + 2 * i] | (frame[3 + 2 * i] << 8));

    pthread_mutex_lock(&imu_info_mutex);
    int calibrating = imu_info.calibration_state == IMU_CALIB_RUNNING;
    switch(frame[1]) {
        case WIT_TYPE_ACC:
            for(int i = 0; i < 3; i++) raw[i] = d[i] / 32768.0 * 16.0;
            if(calibrating) {
                for(int i = 0; i < 3; i++) calib_acc.acc_sum[i] += raw[i];
                calib_acc.n_acc++;
            }
            rotate(calibration.rotation, raw, imu_info.acc_g);
            imu_info.temperature_c = d[3] / 100.0;
            break;
        case WIT_TYPE_GYRO:
            for(int i = 0; i < 3; i++) raw[i] = d[i] / 32768.0 * 2000.0;
            if(calibrating) {
                for(int i = 0; i < 3; i++) calib_acc.gyro_sum[i] += raw[i];
                calib_acc.n_gyro++;
            }
            for(int i = 0; i < 3; i++) raw[i] -= calibration.gyro_bias_dps[i];
            rotate(calibration.rotation, raw, imu_info.gyro_dps);
            break;
        case WIT_TYPE_ANGLE:
            for(int i = 0; i < 3; i++) raw[i] = d[i] / 32768.0 * 180.0;
            if(calibrating) {
                for(int i = 0; i < 3; i++) {
                    calib_acc.angle_sin[i] += sin(raw[i] * M_PI / 180.0);
                    calib_acc.angle_cos[i] += cos(raw[i] * M_PI / 180.0);
                }
                calib_acc.n_angle++;
            }
            for(int i = 0; i < 3; i++) imu_info.angle_deg[i] = wrap_deg(raw[i] - calibration.angle_offset_deg[i]);
            break;
        default:
            pthread_mutex_unlock(&imu_info_mutex);
            return;
    }
    if(calibrating) {
        if(calib_acc.n_acc >= IMU_CALIBRATION_SAMPLES && calib_acc.n_gyro >= IMU_CALIBRATION_SAMPLES && calib_acc.n_angle >= IMU_CALIBRATION_SAMPLES) {
            finish_calibration();
        }
        else if(imu_now_ms() - calib_acc.start_ms > IMU_CALIBRATION_TIMEOUT_MS) {
            fprintf(stderr, "[IMU] Calibration timeout: %d acc, %d gyro, %d angle frames\n", calib_acc.n_acc, calib_acc.n_gyro, calib_acc.n_angle);
            imu_info.calibration_state = IMU_CALIB_FAILED;
        }
    }
    imu_info.available = 1;
    imu_info.last_update_ms = imu_now_ms();
    imu_info_t info = imu_info;
    if(acquisition_debug_is_enabled() && frame[1] == WIT_TYPE_ANGLE) {
        fprintf(stderr, "[IMU] roll=%.2f pitch=%.2f yaw=%.2f acc=%.3f %.3f %.3f g\n",
                imu_info.angle_deg[0], imu_info.angle_deg[1], imu_info.angle_deg[2],
                imu_info.acc_g[0], imu_info.acc_g[1], imu_info.acc_g[2]);
    }
    pthread_mutex_unlock(&imu_info_mutex);

    switch(frame[1]) {
        case WIT_TYPE_ACC:
            publish_var(IMU_ACC_X, info.acc_g[0]);
            publish_var(IMU_ACC_Y, info.acc_g[1]);
            publish_var(IMU_ACC_Z, info.acc_g[2]);
            break;
        case WIT_TYPE_GYRO:
            publish_var(IMU_GYRO_X, info.gyro_dps[0]);
            publish_var(IMU_GYRO_Y, info.gyro_dps[1]);
            publish_var(IMU_GYRO_Z, info.gyro_dps[2]);
            break;
        case WIT_TYPE_ANGLE:
            publish_var(IMU_ROLL, info.angle_deg[0]);
            publish_var(IMU_PITCH, info.angle_deg[1]);
            publish_var(IMU_YAW, info.angle_deg[2]);
            break;
    }
}

static void * thread_imu(void * arg)
{
    (void)arg;
    set_current_thread_affinity(1);
    printf("Entering %s\n", __FUNCTION__);

    pthread_mutex_lock(&imu_info_mutex);
    load_calibration();
    pthread_mutex_unlock(&imu_info_mutex);

    uint8_t frame[WIT_FRAME_LEN];
    int frame_len = 0;
    int last_open_errno = 0;
    int baud_index = 0;

    while(1) {
        int fd = open(IMU_PORTNAME, O_RDONLY | O_NOCTTY | O_NONBLOCK);
        if(fd < 0) {
            if(errno != last_open_errno) fprintf(stderr, "[IMU] Can't open %s: %s; retrying every 1s\n", IMU_PORTNAME, strerror(errno));
            last_open_errno = errno;
            sleep(1);
            continue;
        }
        last_open_errno = 0;
        printf("[IMU] %s opened\n", IMU_PORTNAME);

        int locked = 0;
        int read_failed = 0;
        while(!read_failed) {
            set_interface_attribs(fd, imu_baudrates[baud_index].speed);
            tcflush(fd, TCIFLUSH);
            frame_len = 0;
            long bytes = 0, valid = 0, bad = 0;
            uint64_t window_start = imu_now_ms();

            /* Stay on this baud rate while valid frames keep coming. */
            while(1) {
                struct pollfd pfd = {.fd = fd, .events = POLLIN};
                int pr = poll(&pfd, 1, 200);
                if(pr < 0 && errno == EINTR) continue;
                if(pr < 0 || (pfd.revents & (POLLERR | POLLHUP | POLLNVAL))) {
                    fprintf(stderr, "[IMU] %s disconnected; reopening\n", IMU_PORTNAME);
                    read_failed = 1;
                    break;
                }
                if(pr > 0) {
                    uint8_t buffer[256];
                    ssize_t rd_len = read(fd, buffer, sizeof(buffer));
                    if(rd_len < 0 && (errno == EAGAIN || errno == EINTR)) continue;
                    if(rd_len <= 0) {
                        fprintf(stderr, "[IMU] Read error on %s: %s; reopening\n", IMU_PORTNAME, rd_len < 0 ? strerror(errno) : "EOF");
                        read_failed = 1;
                        break;
                    }
                    bytes += rd_len;
                    for(ssize_t i = 0; i < rd_len; i++) {
                        if(frame_len == 0 && buffer[i] != WIT_HEADER) continue;
                        frame[frame_len++] = buffer[i];
                        if(frame_len < WIT_FRAME_LEN) continue;

                        uint8_t checksum = 0;
                        for(int j = 0; j < WIT_FRAME_LEN - 1; j++) checksum += frame[j];
                        if(checksum == frame[WIT_FRAME_LEN - 1]) {
                            process_frame(frame);
                            valid++;
                            frame_len = 0;
                        }
                        else {
                            bad++;
                            /* Lost sync: restart from the next 0x55 inside the rejected frame. */
                            int next = 1;
                            while(next < WIT_FRAME_LEN && frame[next] != WIT_HEADER) next++;
                            frame_len = WIT_FRAME_LEN - next;
                            memmove(frame, &frame[next], frame_len);
                        }
                    }
                }

                if(imu_now_ms() - window_start < IMU_BAUD_PROBE_MS) continue;
                if(acquisition_debug_is_enabled())
                    fprintf(stderr, "[IMU] %d baud: %ld bytes, %ld valid frames, %ld bad checksums in %d ms\n",
                            imu_baudrates[baud_index].value, bytes, valid, bad, IMU_BAUD_PROBE_MS);
                if(valid == 0) break;
                if(!locked) printf("[IMU] WT901C found at %d baud\n", imu_baudrates[baud_index].value);
                locked = 1;
                bytes = valid = bad = 0;
                window_start = imu_now_ms();
            }

            if(read_failed) break;
            if(locked) fprintf(stderr, "[IMU] No valid frame for %d ms at %d baud; probing again\n", IMU_BAUD_PROBE_MS, imu_baudrates[baud_index].value);
            else if(bytes == 0) fprintf(stderr, "[IMU] No byte received at %d baud\n", imu_baudrates[baud_index].value);
            else fprintf(stderr, "[IMU] %ld bytes but no valid WitMotion frame at %d baud\n", bytes, imu_baudrates[baud_index].value);
            if(!locked) baud_index = (baud_index + 1) % IMU_NB_BAUDRATES;
            locked = 0;
        }
        close(fd);
        sleep(1);
    }
    return NULL;
}

void start_thread_imu()
{
    pthread_create(&th_imu, NULL, thread_imu, NULL);
    pthread_detach(th_imu);
}
