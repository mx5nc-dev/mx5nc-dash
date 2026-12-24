#ifndef thread_can_h
#define thread_can_h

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

/**********************
 * GLOBAL PROTOTYPES
 **********************/
void start_thread_can();

/* 14point7 Spartan 3, default CAN Id 1024 (0x400), DLC 4, 50Hz, big-endian */
#define SPARTAN_CAN_ID 0x400

typedef enum {
	SPARTAN_STATUS_RESERVED = 0,
	SPARTAN_STATUS_WAITING_FOR_TRIGGER = 1,
	SPARTAN_STATUS_HEATING = 2,
	SPARTAN_STATUS_NORMAL_OPERATION = 3,
} spartan_status_t;


/**********************
 *      MACROS
 **********************/

#ifdef __cplusplus
} /*extern "C"*/
#endif

#endif /*LV_dash_H*/
