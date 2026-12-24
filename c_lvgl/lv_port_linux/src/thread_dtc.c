#ifndef _DEFAULT_SOURCE
#define _DEFAULT_SOURCE
#endif

#include "thread_dtc.h"
#include "vars.h"

#include <pthread.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <linux/can.h>

#define DTC_ECU_REQUEST_ID 0x7e0
#define DTC_ECU_RESPONSE_ID 0x7e8
#define DTC_TIMEOUT_MS 2000
#define DTC_BUFFER_SIZE 64
#define DTC_SERVICE_SCAN 0x03
#define DTC_SERVICE_CLEAR 0x04
#define DTC_NRC_PENDING 0x78

typedef enum {
    STEP_NONE,
    STEP_SEND_SCAN,
    STEP_SEND_CLEAR,
    STEP_WAIT_SCAN,
    STEP_WAIT_CLEAR,
} step_t;

static pthread_mutex_t dtc_mutex = PTHREAD_MUTEX_INITIALIZER;
static dtc_info_t info;
static step_t step;
static uint64_t deadline_ms;
static unsigned char buffer[DTC_BUFFER_SIZE];
static int expected;
static int received;
static int next_sequence;
static bool receiving_multiframe;

static uint64_t now_ms(void)
{
    struct timespec now;
    clock_gettime(CLOCK_MONOTONIC, &now);
    return (uint64_t)now.tv_sec * 1000 + now.tv_nsec / 1000000;
}

static void fail(const char * message)
{
    info.state = DTC_STATE_ERROR;
    snprintf(info.message, sizeof(info.message), "%s", message);
    step = STEP_NONE;
    receiving_multiframe = false;
}

static void start_request(step_t first_step)
{
    pthread_mutex_lock(&dtc_mutex);
    if(step != STEP_NONE) {
        pthread_mutex_unlock(&dtc_mutex);
        return;
    }
    info.count = 0;
    info.message[0] = '\0';
    if(!can_ok) {
        fail("CAN bus unavailable");
    }
    else {
        info.state = DTC_STATE_BUSY;
        step = first_step;
        deadline_ms = now_ms() + DTC_TIMEOUT_MS;
        receiving_multiframe = false;
    }
    pthread_mutex_unlock(&dtc_mutex);
}

void dtc_request_scan(void)
{
    start_request(STEP_SEND_SCAN);
}

void dtc_request_clear(void)
{
    start_request(STEP_SEND_CLEAR);
}

void dtc_get_info(dtc_info_t * out)
{
    pthread_mutex_lock(&dtc_mutex);
    *out = info;
    pthread_mutex_unlock(&dtc_mutex);
}

static void finish_scan(void)
{
    static const char letters[] = {'P', 'C', 'B', 'U'};
    static const char hex[] = "0123456789ABCDEF";
    const unsigned char * payload = buffer + 1;
    int payload_len = expected - 1;

    /* J1979 over CAN: a leading count byte makes the payload length odd. */
    if(payload_len % 2 == 1) {
        payload++;
        payload_len--;
    }

    info.count = 0;
    for(int i = 0; i + 1 < payload_len && info.count < DTC_MAX_COUNT; i += 2) {
        unsigned char high = payload[i];
        unsigned char low = payload[i + 1];
        if(high == 0 && low == 0) continue;
        char * code = info.codes[info.count++];
        code[0] = letters[high >> 6];
        code[1] = (char)('0' + ((high >> 4) & 3));
        code[2] = hex[high & 0xf];
        code[3] = hex[low >> 4];
        code[4] = hex[low & 0xf];
        code[5] = '\0';
    }
    info.state = DTC_STATE_SCAN_DONE;
    step = STEP_NONE;
    receiving_multiframe = false;
}

static void send_flow_control(int socket_fd)
{
    struct can_frame frame;
    memset(&frame, 0, sizeof(frame));
    frame.can_id = DTC_ECU_REQUEST_ID;
    frame.can_dlc = 8;
    frame.data[0] = 0x30;
    if(write(socket_fd, &frame, sizeof(frame)) != sizeof(frame)) fail("CAN write failed");
}

bool dtc_tx_poll(int socket_fd)
{
    pthread_mutex_lock(&dtc_mutex);
    if(step == STEP_NONE) {
        pthread_mutex_unlock(&dtc_mutex);
        return false;
    }

    if(step == STEP_SEND_SCAN || step == STEP_SEND_CLEAR) {
        struct can_frame frame;
        memset(&frame, 0, sizeof(frame));
        frame.can_id = DTC_ECU_REQUEST_ID;
        frame.can_dlc = 8;
        frame.data[0] = 1;
        frame.data[1] = step == STEP_SEND_SCAN ? DTC_SERVICE_SCAN : DTC_SERVICE_CLEAR;
        if(write(socket_fd, &frame, sizeof(frame)) != sizeof(frame)) {
            fail("CAN write failed");
        }
        else {
            step = step == STEP_SEND_SCAN ? STEP_WAIT_SCAN : STEP_WAIT_CLEAR;
            deadline_ms = now_ms() + DTC_TIMEOUT_MS;
        }
    }
    else if(now_ms() > deadline_ms) {
        fail("No response from ECU");
    }

    bool busy = step != STEP_NONE;
    pthread_mutex_unlock(&dtc_mutex);
    return busy;
}

bool dtc_rx_frame(int socket_fd, const struct can_frame * frame)
{
    if(frame->can_id != DTC_ECU_RESPONSE_ID || frame->can_dlc < 2) return false;

    pthread_mutex_lock(&dtc_mutex);
    bool consumed = false;
    int pci = frame->data[0];

    if(step != STEP_WAIT_SCAN && step != STEP_WAIT_CLEAR) {
        pthread_mutex_unlock(&dtc_mutex);
        return false;
    }

    int service = step == STEP_WAIT_SCAN ? DTC_SERVICE_SCAN : DTC_SERVICE_CLEAR;

    if(pci >= 3 && pci <= 7 && frame->data[1] == 0x7f && frame->data[2] == service) {
        consumed = true;
        if(frame->data[3] == DTC_NRC_PENDING) {
            deadline_ms = now_ms() + DTC_TIMEOUT_MS;
        }
        else {
            char message[DTC_MESSAGE_LEN];
            snprintf(message, sizeof(message), "ECU refused (NRC 0x%02X)", frame->data[3]);
            fail(message);
        }
    }
    else if(pci <= 7 && step == STEP_WAIT_SCAN && frame->data[1] == 0x40 + DTC_SERVICE_SCAN) {
        consumed = true;
        expected = pci < DTC_BUFFER_SIZE ? pci : DTC_BUFFER_SIZE;
        memcpy(buffer, &frame->data[1], (size_t)expected);
        finish_scan();
    }
    else if(pci <= 7 && step == STEP_WAIT_CLEAR && frame->data[1] == 0x40 + DTC_SERVICE_CLEAR) {
        consumed = true;
        info.count = 0;
        info.state = DTC_STATE_CLEAR_DONE;
        step = STEP_NONE;
    }
    else if((pci & 0xf0) == 0x10 && step == STEP_WAIT_SCAN && frame->can_dlc >= 3 && frame->data[2] == 0x40 + DTC_SERVICE_SCAN) {
        consumed = true;
        int total = ((pci & 0x0f) << 8) | frame->data[1];
        expected = total < DTC_BUFFER_SIZE ? total : DTC_BUFFER_SIZE;
        received = expected < 6 ? expected : 6;
        memcpy(buffer, &frame->data[2], (size_t)received);
        next_sequence = 1;
        receiving_multiframe = true;
        deadline_ms = now_ms() + DTC_TIMEOUT_MS;
        send_flow_control(socket_fd);
        if(receiving_multiframe && received >= expected) finish_scan();
    }
    else if((pci & 0xf0) == 0x20 && receiving_multiframe) {
        consumed = true;
        if((pci & 0x0f) != next_sequence) {
            fail("Multi-frame sequence error");
        }
        else {
            int chunk = expected - received < 7 ? expected - received : 7;
            memcpy(buffer + received, &frame->data[1], (size_t)chunk);
            received += chunk;
            next_sequence = (next_sequence + 1) & 0x0f;
            deadline_ms = now_ms() + DTC_TIMEOUT_MS;
            if(received >= expected) finish_scan();
        }
    }

    pthread_mutex_unlock(&dtc_mutex);
    return consumed;
}
