
#ifndef THREAD_SERIAL_H
#define THREAD_SERIAL_H

#ifdef __cplusplus
extern "C" {
#endif

/*********************
 *      INCLUDES
 *********************/


/*********************
 *      DEFINES
 *********************/
#define SERIAL_HISTORY_SIZE 3
#define SERIAL_MESSAGE_MAX_LEN 128

/**********************
 *      TYPEDEFS
 **********************/
typedef struct {
    char messages[SERIAL_HISTORY_SIZE][SERIAL_MESSAGE_MAX_LEN];
    int count; /* number of valid messages, most recent first */
} serial_history_t;

/**********************
 * GLOBAL PROTOTYPES
 **********************/
void start_thread_serial();
void serial_get_history(serial_history_t * history);
int set_interface_attribs(int fd, int speed);


/**********************
 *      MACROS
 **********************/

#ifdef __cplusplus
} /*extern "C"*/
#endif

#endif /* THREAD_SERIAL_H */
