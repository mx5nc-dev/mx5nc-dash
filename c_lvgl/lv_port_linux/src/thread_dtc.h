#ifndef thread_dtc_h
#define thread_dtc_h

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DTC_MAX_COUNT 16
#define DTC_CODE_LEN 6
#define DTC_MESSAGE_LEN 48

typedef enum {
    DTC_STATE_IDLE,
    DTC_STATE_BUSY,
    DTC_STATE_SCAN_DONE,
    DTC_STATE_CLEAR_DONE,
    DTC_STATE_ERROR,
} dtc_state_t;

typedef struct {
    dtc_state_t state;
    int count;
    char codes[DTC_MAX_COUNT][DTC_CODE_LEN];
    char message[DTC_MESSAGE_LEN];
} dtc_info_t;

/* UI side: ignored while a request is already in progress. */
void dtc_request_scan(void);
void dtc_request_clear(void);
void dtc_get_info(dtc_info_t * info);

/* CAN threads side (thread_can.c). */
struct can_frame;
/* TX thread: sends the pending request; returns true while the polling must stay paused. */
bool dtc_tx_poll(int socket_fd);
/* RX thread: returns true when the frame belongs to the DTC exchange. */
bool dtc_rx_frame(int socket_fd, const struct can_frame * frame);

#ifdef __cplusplus
} /*extern "C"*/
#endif

#endif
