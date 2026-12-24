#ifndef vars_h
#define vars_h

#ifdef __cplusplus
extern "C" {
#endif

/*********************
 *      INCLUDES
 *********************/
#include "lvgl/lvgl.h"
#include <stdint.h>

/*********************
 *      DEFINES
 *********************/
#define Y_ORIGIN 100 /* vertical origin applied to every widget on every dash screen */

/* UNUSED is a placeholder for empty layout cells, it has no vars[] entry (-1 keeps RPM at index 0). */
enum vars_id {UNUSED=-1,RPM=0,VSS,MAP, MAF,FUELSYS ,LOAD_CALC ,ECT , STFT, LTFT,FT , SPARKADV, IAT, TP, EQ_RAT11,VPWR , LOAD_ABS, lOAD_UNCORR,EQ_RAT_DSD,OILT ,CAT11_DSD, OILP, GEAR, INJDUTYCYCLE,FUEL_PW ,KNOCKR ,MAFV ,SW1 ,SW2 ,SW3 ,SW4 ,SW5,SW6 ,ACCS_SW ,CPP_SW, BPA_SW, IDLE_SW, BOO_SW,INGEAR_SW ,PSP_SW , HIDET_SW , LAMBDA_SW,FAN1 ,FAN2 , FAN3 ,FAN, IMRC , MIL_SW, IMTV,  ETC_DSD_DEG, ETC_ACT_DEG ,APP,IDLE ,SCCS_V,DTC_CNT,DTC_CNTD,SW7,DSC_SW,KS_MAG,KS_BACKGROUND,KS_THRESHOLD,KS_MAG_EMA,VCT_ACTUAL,VCT_DESIRED,VSS_RL,VSS_RR,IPW_TRANSIENT,DBW_TQ_DRIVER,DBW_TQ_FINAL,DSC_TQ_LIMIT,DSC_TQ_REQ,VT_ACT_ERR,VT_ACT,PNP_SW,KNOCKR_ACC,DBW_TQ_EST,DBW_TQ_IND,DBW_BMEP,DFCO_MULT,
/* PID_LAST marks the end of the PID-polled vars: the "for(i=0;i<=PID_LAST;i++)" loops (CAN polling, record, simulation)
 * cover everything above. New polled vars go BEFORE this line, at the end of the list above.
 * Vars below (derived/CAN-push/GPS/IMU) are skipped by those loops: also list them in extra_var_ids[] (vars.c),
 * the single place read by timeout/simulation/recording. */
PID_LAST=DFCO_MULT,
CLOSED_LOOP,CC,SPARTAN_STATUS,SPARTAN_TEMP,SPARTAN_LAMBDA,SP_LED,SPARTAN_LAMBDA_A,SPARTAN_HEATER_A,SP_LED_A,VGPS,VGPS2,GPS_LAT,GPS_LONG,GPS_ALT,
IMU_ROLL,IMU_PITCH,IMU_YAW,IMU_ACC_X,IMU_ACC_Y,IMU_ACC_Z,IMU_GYRO_X,IMU_GYRO_Y,IMU_GYRO_Z,ODO };
//enum vars_id {RPM=0,VSS,MAP, MAF,FUELSYS ,LOAD_CALC ,ECT , STFT, LTFT,FT , SPARKADV, IAT, TP, EQ_RAT11,VPWR , LOAD_ABS, EQ_RAT_DSD,OILT ,CAT11_DSD, OILP, GEAR, INJDUTYCYCLE,FUEL_PW ,KNOCKR ,MAFV ,SW1 ,SW2 ,SW3 ,SW4 ,SW5 ,ACCS_SW , BOO_SW,INGEAR_SW ,PSP_SW , HIDET_SW , LAMBDA_SW,FAN1 ,FAN2 , FAN3 ,FAN, IMRC , IMTV,  ETC_DSD_DEG, ETC_ACT_DEG ,APP ,VT_ACT,PID_LAST=VT_ACT };

enum PID_MODE {OBD2=1,MODE_22=0x22,MODE_23=0x23};

enum LOOP_STATE {OFF=0, OL_LOWT=1, CLOSED=2,OPEN=4,OL_FAIL=8,CL_FAIL=16};
enum FAN_SPEED {FAN_OFF=0, FAN_LOW,FAN_MED,FAN_FULL};
enum CC_STATE {CC_ON_OFF=0, CC_CANCEL, CC_SET, CC_RES, CC_NORMAL};
typedef enum {NA, INFO, WARN, STATUS} var_type_t;



#define NB_VARS (ODO + 1)

/**********************
 *      TYPEDEFS
 **********************/


 typedef struct
 {
    uint32_t nb_pids_tx_per_sec;
    uint32_t nb_pids_tx_error_per_sec;

    uint32_t nb_pids_rx_per_sec;

    uint32_t cycle_ms;
 } _stats;

typedef struct
{
    char name[16];
    int id;
    var_type_t type;
    double value;
    double simu_incr;
    bool simulation_enabled;
    double min;
    double center;
    double max;

    char unit[8];
    char fmt[8];


    int pid_mode;
    int sample_group;
    int pid;
    int pid_size;
    double scaling;
    double offset;
    uint64_t lastupdate;
    int bitpos;
    bool is_signed;

    int refreshed;
    int formatted_refreshed;
    double formatted_value;

    char str[16];
    int torecord;

    int persec;

    double multiplier;
    int arc_mode;
    lv_color_t color;
    lv_color_t color_below;
    lv_color_t color_over;
    double tolerance;

    double warn_over;
    double warn_below;

} _vars;
/**********************
 * GLOBAL PROTOTYPES
 **********************/
void vars_init();
_vars *get_var(int id);
_vars * find_var(int pid);

extern _vars **vars;
extern _stats stats;

extern char record_enabled;

extern int write_usb_enable;

extern int can_ok;

void refresh_pid(_vars *v);
void update_calculated_values();
void acquisition_debug_enable(void);
bool acquisition_debug_is_enabled(void);
void acquisition_debug_log(const char * source, const _vars * variable);

/* Vars excluded from the PID_LAST loops (see enum comment); timeout/simulation/recording all iterate this. */
extern const int extra_var_ids[];
extern const int nb_extra_var_ids;

/**********************
 *      MACROS
 **********************/

#ifdef __cplusplus
} /*extern "C"*/
#endif

#endif /*LV_dash_H*/
