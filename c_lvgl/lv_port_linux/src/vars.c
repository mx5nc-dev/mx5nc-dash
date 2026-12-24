#define _DEFAULT_SOURCE /* needed for usleep() */

#include "vars.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

#include <math.h>
#include <time.h>

_vars **vars=NULL;

_stats stats;

char record_enabled=0;

int write_usb_enable=0;

int can_ok=1;
static bool acquisition_debug_enabled;

void acquisition_debug_enable(void)
{
    acquisition_debug_enabled = true;
}

bool acquisition_debug_is_enabled(void)
{
    return acquisition_debug_enabled;
}

void acquisition_debug_log(const char * source, const _vars * variable)
{
    if(!acquisition_debug_enabled) return;
    fprintf(stderr, "[%s] %s=%.10g%s\n", source, variable->name, variable->value, variable->unit);
}

/* Static description of a variable. Only the fields that differ from VAR_DEFAULTS need to be given (see VAR). */
typedef struct
{
    int id;               /* index in vars[] (enum vars_id) */
    const char *name;     /* label shown/recorded, max 15 chars; defaults to the enum name */
    const char *fmt;      /* printf format of the displayed value; "" = "%4.0f" */
    const char *unit;     /* displayed unit, max 7 chars */
    double min;           /* lower bound of gauges; also the initial value */
    double center;        /* gauge origin (arc/bar start), e.g. 0 for a +/- gauge */
    double max;           /* upper bound of gauges */
    int pid_mode;         /* OBD2 / MODE_22 / MODE_23: request type used by thread_can */
    int pid;              /* PID requested on the CAN bus; 0 = not polled (derived, or pushed by another thread) */
    int sample_group;     /* when polled, requested once every N cycles: 1 = every cycle, 2 = every other cycle... (never 0 if pid != 0) */
    double scaling;       /* physical value = raw * scaling + offset */
    double offset;        /* see scaling */
    double simu_incr;     /* step per tick in simulation mode */
    int pid_size;         /* size of the raw answer in bits (8/16/32), or 1 for a flag extracted from another PID */
    int bitpos;           /* for pid_size=1: bit of the parent PID value holding this flag */
    bool is_signed;       /* pid_size=16 only: raw answer is a two's complement s16 */
    int torecord;         /* 1 = logged by thread_record */
    var_type_t type;      /* NA, or INFO/WARN/STATUS for indicator lamps */
} var_def_t;

#define VAR_DEFAULTS .fmt="", .unit="", .sample_group=1, .scaling=1, .simu_incr=0.1, .pid_size=8, .torecord=1, .type=NA

/* VAR(ID, .field=value, ...) declares vars[ID]; unspecified fields take VAR_DEFAULTS (others: 0). */
#define VAR(var_id, ...) create_var(&(const var_def_t){.id=var_id, .name=#var_id, VAR_DEFAULTS, __VA_ARGS__})

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Woverride-init" /* VAR() deliberately overrides VAR_DEFAULTS */

static _vars *create_var(const var_def_t *d)
{
    _vars *v=(_vars *)malloc(sizeof(_vars));

    strncpy(v->name,d->name,16);
    v->id=d->id;
    v->type=d->type;
    v->min=d->min;
    v->center=d->center;
    v->max=d->max;
    v->value=d->min;

    if(strnlen(d->fmt,8)==0)
        sprintf(v->fmt,"%%4.0f");
    else
        strncpy(v->fmt,d->fmt,8);
    strncpy(v->unit,d->unit,8);

    v->pid_mode=d->pid_mode;
    v->sample_group=d->sample_group;
    v->pid=d->pid;
    v->scaling=d->scaling;
    v->offset=d->offset;
    v->lastupdate=UINT64_MAX;

    v->simu_incr=d->simu_incr;
    v->simulation_enabled=true;
    v->pid_size=d->pid_size;
    v->bitpos=d->bitpos;
    v->is_signed=d->is_signed;
    v->refreshed=0;
    v->formatted_refreshed=-1;
    v->formatted_value=v->value;
    vars[d->id]=v;

    v->torecord=d->torecord;

    sprintf(v->str,"-");

    v->persec=0;

    v->multiplier=1.0;
    v->arc_mode=LV_ARC_MODE_NORMAL;
    v->color=lv_color_make(0,255,0);
    v->color_below=lv_color_make(0,255,0);
    v->color_over=lv_color_make(0,255,0);

    v->tolerance=0;

    v->warn_over=v->max;
    v->warn_below=v->min;

    return v;
}

/* Post-creation tuning done with get_var(ID)->field:
 * warn_over/warn_below: thresholds that switch the widget to color_over/color_below;
 * multiplier/arc_mode/tolerance: arc gauge rendering (see the widgets using them). */
void vars_init()
{

  vars=(_vars**)calloc(NB_VARS,sizeof(_vars**));

    /* ---- Engine speed, vehicle speed, gear ---- */
    VAR(RPM, .fmt="%5.f", .max=7200, .pid_mode=OBD2, .pid=0xc, .scaling=0.25, .simu_incr=50, .pid_size=16);
    get_var(RPM)->warn_over=6000.0;
    get_var(RPM)->color_over=lv_color_make(247,97,27);
    VAR(VSS, .fmt="%3.f", .unit="km/h", .max=220, .pid_mode=OBD2, .pid=0xd, .sample_group=2);
    VAR(GEAR, .fmt="%1.0f", .max=7, .pid_mode=OBD2);
    VAR(IDLE, .min=600, .center=600, .max=2000, .pid_mode=MODE_22, .pid=0x96E, .sample_group=3, .scaling=0.25, .pid_size=16);

    /* ---- Temperatures and pressures ---- */
    VAR(ECT, .unit="°C", .max=150, .pid_mode=OBD2, .pid=0x5, .sample_group=8, .offset=-40);
    get_var(ECT)->warn_over=110.0;
    get_var(ECT)->color_over=lv_color_make(247,97,27);
    get_var(ECT)->warn_below=63.0;
    get_var(ECT)->color_below=lv_color_make(4,66,212);
    VAR(IAT, .unit="°C", .min=-40, .center=-40, .max=100, .pid_mode=OBD2, .pid=0xf, .sample_group=8, .offset=-40);
    VAR(OILT, .unit="°C", .min=-40, .center=-40, .max=200, .pid_mode=OBD2, .sample_group=2);
    get_var(OILT)->warn_over=110.0;
    get_var(OILT)->color_over=lv_color_make(247,97,27);
    get_var(OILT)->warn_below=63.0;
    get_var(OILT)->color_below=lv_color_make(4,66,212);
    VAR(OILP, .unit="kPa", .max=1000, .pid_mode=OBD2, .sample_group=2);
    VAR(MAP, .unit="kPa", .max=110, .pid_mode=OBD2, .pid=0xb);
    VAR(CAT11_DSD, .max=1000, .pid_mode=OBD2, .pid=0x3C, .sample_group=3, .scaling=0.1, .offset=-40, .pid_size=16);
    get_var(CAT11_DSD)->warn_over=700.0;
    get_var(CAT11_DSD)->color_over=lv_color_make(247,97,27);

    /* ---- Air and load ---- */
    VAR(MAF, .unit="g/s", .max=200, .pid_mode=OBD2, .pid=0x10, .scaling=0.01, .simu_incr=1, .pid_size=16);
    VAR(MAFV, .unit="V", .max=5, .pid_mode=MODE_22, .pid=0x1177, .scaling=1.0/4096.0, .pid_size=16);
    VAR(LOAD_CALC, .unit="%", .max=100, .pid_mode=OBD2, .pid=0x4, .scaling=0.392156862745098);
    VAR(LOAD_ABS, .unit="%", .max=100, .pid_mode=OBD2, .pid=0x43, .scaling=0.392156862745098, .pid_size=16);

    /* ---- Fuel and lambda ---- */
    VAR(FUELSYS, .max=16, .pid_mode=OBD2, .pid=0x3, .scaling=0.00390625, .pid_size=16);
    VAR(CLOSED_LOOP, .name="CL_LOOP", .fmt="%1.0f", .max=1, .simu_incr=0, .pid_size=1, .torecord=0, .type=INFO);
    VAR(STFT, .fmt="%2.1f", .unit="%", .min=-25, .center=-25, .max=25, .pid_mode=OBD2, .pid=0x6, .scaling=0.78125, .offset=-100);
    VAR(LTFT, .fmt="%2.1f", .unit="%", .min=-25, .center=-25, .max=25, .pid_mode=OBD2, .pid=0x7, .sample_group=2, .scaling=0.78125, .offset=-100, .simu_incr=0.01);
    VAR(FT, .fmt="%2.1f", .unit="%", .min=-25, .max=25, .pid_mode=OBD2);
    get_var(FT)->multiplier=10.0;
    get_var(FT)->arc_mode=LV_ARC_MODE_SYMMETRICAL;
    get_var(FT)->color=lv_color_make(0,255,0);
    get_var(FT)->color_below=lv_color_make(237,95,0);
    get_var(FT)->color_over=lv_color_make(237,95,0);
    get_var(FT)->tolerance=8;
    VAR(EQ_RAT11, .name="Lambda", .fmt="%3.2f", .min=0.7, .center=1.0, .max=1.2, .pid_mode=OBD2, .pid=0x34, .scaling=2.0/65535.0, .simu_incr=0.001, .pid_size=16);
    get_var(EQ_RAT11)->multiplier=100.0;
    get_var(EQ_RAT11)->arc_mode=LV_ARC_MODE_SYMMETRICAL;
    get_var(EQ_RAT11)->color=lv_color_make(0,255,0);
    get_var(EQ_RAT11)->color_below=lv_color_make(255,50,0);
    get_var(EQ_RAT11)->color_over=lv_color_make(0,50,255);
    get_var(EQ_RAT11)->tolerance=0.05;
    VAR(EQ_RAT_DSD, .fmt="%2.2f", .unit="L", .min=0.5, .center=0.5, .max=1.3, .pid_mode=OBD2, .pid=0x44, .scaling=2.0/65535.0, .simu_incr=0.05, .pid_size=16);
    VAR(FUEL_PW, .fmt="%4.1f", .unit="ms", .max=20, .pid_mode=MODE_22, .pid=0x1410, .scaling=0.008, .pid_size=16);
    VAR(INJDUTYCYCLE, .name="DUTY", .unit="%", .max=100, .pid_mode=OBD2);
    get_var(INJDUTYCYCLE)->warn_over=75.0;
    get_var(INJDUTYCYCLE)->color_over=lv_color_make(247,97,27);

    /* ---- Ignition and knock ---- */
    VAR(SPARKADV, .unit="°", .max=60, .pid_mode=OBD2, .pid=0xe, .scaling=0.5, .offset=-64);
    VAR(KNOCKR, .unit="°", .max=90, .pid_mode=MODE_22, .pid=0x1746, .scaling=0.3521126761);
    get_var(KNOCKR)->warn_over=10;
    get_var(KNOCKR)->color_over=lv_color_make(247,97,27);

    /* ---- Throttle, pedal and VCT ---- */
    VAR(TP, .unit="%", .max=100, .pid_mode=OBD2, .pid=0x11, .scaling=0.392156862745098);
    VAR(ETC_DSD_DEG, .name="ETC_DSD", .unit="°", .max=90, .pid_mode=MODE_22, .pid=0x091A, .scaling=0.001953125, .pid_size=16);
    VAR(ETC_ACT_DEG, .name="ETC_ACT", .unit="°", .max=90, .pid_mode=MODE_22, .pid=0x093C, .scaling=0.001953125, .pid_size=16);
    VAR(APP, .unit="%", .max=100, .pid_mode=MODE_22, .pid=0x1340, .scaling=0.3921568627);
    VAR(VT_ACT, .unit="°", .max=50, .pid_mode=MODE_22, .pid=0x16CD, .scaling=0.0625, .pid_size=16, .is_signed=true);
    VAR(VT_ACT_ERR, .unit="°", .min=-50, .max=50, .pid_mode=MODE_22, .pid=0x16CE, .scaling=0.0625, .pid_size=16, .is_signed=true);

    /* ---- Electrical and cruise control ---- */
    VAR(VPWR, .fmt="%.1f", .unit="V", .min=10, .center=10, .max=16, .pid_mode=OBD2, .pid=0x42, .sample_group=3, .scaling=0.001, .pid_size=16);
    VAR(SCCS_V, .fmt="%.2f", .unit="V", .max=5, .pid_mode=MODE_22, .pid=0xA216, .sample_group=2, .scaling=0.0000762951095, .simu_incr=0.01, .pid_size=16);
    VAR(CC, .fmt="%1.0f", .min=CC_ON_OFF, .center=CC_ON_OFF, .max=CC_NORMAL, .simu_incr=1, .type=STATUS);
    get_var(CC)->simulation_enabled=false;

    /* ---- Switches: one MODE_22 DID (SWx) holds several flags, extracted by bitpos in thread_can ---- */
    /* SW1 0x1101: bits from the LSB (SWITCH_INPUTS_LFH9EE.md); INGEAR is a computed state, not a physical switch */
    VAR(SW1, .max=1, .pid_mode=MODE_22, .pid=0x1101, .torecord=0, .type=INFO);
    VAR(ACCS_SW, .max=1, .pid_mode=MODE_22, .pid_size=1, .bitpos=0, .type=INFO);
    VAR(BOO_SW, .max=1, .pid_mode=MODE_22, .pid_size=1, .bitpos=1, .type=INFO);
    VAR(INGEAR_SW, .max=1, .pid_mode=MODE_22, .pid_size=1, .bitpos=3, .type=INFO);
    VAR(PSP_SW, .max=1, .pid_mode=MODE_22, .pid_size=1, .bitpos=7, .type=INFO);
    /* SW2 0x1103: FAN1 0x04, FAN2 0x08, IMRC 0x10 (unconfirmed), MIL_SW 0x20 (PID_DID_LISTE_LFH9EE.md: the mask order in its table header is reversed, its description text is right) */
    VAR(SW2, .max=1, .pid_mode=MODE_22, .pid=0x1103, .sample_group=2, .torecord=0, .type=INFO);
    VAR(FAN1, .max=1, .pid_mode=MODE_22, .pid_size=1, .bitpos=2, .torecord=0, .type=INFO);
    VAR(FAN2, .max=1, .pid_mode=MODE_22, .pid_size=1, .bitpos=3, .torecord=0, .type=INFO);
    VAR(IMRC, .max=1, .pid_mode=MODE_22, .pid_size=1, .bitpos=4, .torecord=0, .type=INFO);
    VAR(MIL_SW, .max=1, .pid_mode=MODE_22, .pid_size=1, .bitpos=5, .type=WARN);
    /* SW3 0x0967 (2 bytes: flags of byte 2 are bits 0-7) */
    VAR(SW3, .max=1, .pid_mode=MODE_22, .pid=0x0967, .sample_group=2, .pid_size=16, .torecord=0, .type=INFO);
    VAR(FAN3, .max=1, .pid_mode=MODE_22, .pid_size=1, .bitpos=2, .torecord=0, .type=INFO);
    /* FAN is derived from FAN1/FAN2/FAN3 */
    VAR(FAN, .max=1, .pid_mode=MODE_22, .pid_size=1, .type=INFO);
    /* SW4 0x1706 */
    VAR(SW4, .max=1, .pid_mode=MODE_22, .pid=0x1706, .sample_group=2, .torecord=0, .type=INFO);
    VAR(HIDET_SW, .name="HIDET", .max=1, .pid_mode=MODE_22, .pid_size=1, .type=WARN);
    VAR(LAMBDA_SW, .max=1, .pid_mode=MODE_22, .scaling=0.25, .pid_size=1, .bitpos=6, .type=WARN);
    /* SW5 0x160d */
    VAR(SW5, .max=1, .pid_mode=MODE_22, .pid=0x160d, .sample_group=2, .torecord=0, .type=INFO);
    VAR(IMTV, .max=1, .pid_mode=MODE_22, .pid_size=1, .bitpos=1, .type=INFO);
    /* SW6 0xA211 (2 bytes read as u16: byte 2 = bits 0-7, byte 1 = bits 8-15): CPP bit 0, BPA bit 1, PNP bit 10,
     * IDLE_SW bit 12 = IVS in SWITCH_INPUTS_LFH9EE.md (unconfirmed role); kept named NOT_IDLE for the CSV header */
    VAR(SW6, .max=1, .pid_mode=MODE_22, .pid=0xA211, .pid_size=16, .torecord=0, .type=INFO);
    VAR(CPP_SW, .max=1, .pid_mode=MODE_22, .pid_size=1, .type=INFO);
    VAR(BPA_SW, .max=1, .pid_mode=MODE_22, .pid_size=1, .bitpos=1, .type=INFO);
    VAR(IDLE_SW, .name="NOT_IDLE", .max=1, .pid_mode=MODE_22, .pid_size=1, .bitpos=12, .type=INFO);
    VAR(PNP_SW, .max=1, .pid_mode=MODE_22, .pid_size=1, .bitpos=10, .type=INFO);
    /* SW7 0x1708: bit 0x40 = DSC torque reduction active (named g_bVCT_Mode in Ghidra) */
    VAR(SW7, .max=1, .pid_mode=MODE_22, .pid=0x1708, .sample_group=2, .torecord=0, .type=INFO);
    VAR(DSC_SW, .name="DSC_TQ", .max=1, .pid_mode=MODE_22, .pid_size=1, .bitpos=6, .type=WARN);

    /* ---- Diagnostic trouble code counters (slow: sample_group 8 = every 8th cycle, the maximum) ---- */
    VAR(DTC_CNT, .max=255, .pid_mode=MODE_22, .pid=0x0200, .sample_group=8);
    VAR(DTC_CNTD, .max=255, .pid_mode=MODE_22, .pid=0x0202, .sample_group=8);

    /* ---- MODE_23: RAM address, 4 bytes read; pid_size 16 = u16 at the address (scaling/offset applied), otherwise float32 (scaling/offset ignored) ---- */
    VAR(lOAD_UNCORR, .name="LOAD_U", .fmt="%1.2f", .max=1.5, .pid_mode=MODE_23, .pid=0xffff6e58);
    /* Knock sensor; max is a placeholder, the real range is not documented in pid.md */
    VAR(KS_MAG, .fmt="%.1f", .max=1000, .pid_mode=MODE_23, .pid=0xffff4e20);
    VAR(KS_BACKGROUND, .name="KS_BG", .fmt="%.1f", .max=1000, .pid_mode=MODE_23, .pid=0xffff4e3c);
    VAR(KS_THRESHOLD, .name="KS_THR", .fmt="%.1f", .max=1000, .pid_mode=MODE_23, .pid=0xffff4e58);
    VAR(KS_MAG_EMA, .name="KS_EMA", .fmt="%.1f", .max=1000, .pid_mode=MODE_23, .pid=0xffff4e38);
    /* ECU knock retard accumulator (RAM_g_fHiDet_KRAccum), float of unknown unit and range: max is a placeholder */
    VAR(KNOCKR_ACC, .fmt="%.2f", .max=100, .pid_mode=MODE_23, .pid=0xffff7c30);
    VAR(VCT_ACTUAL, .name="VCT_ACT", .fmt="%.1f", .unit="°", .max=50, .pid_mode=MODE_23, .pid=0xffff81fc);
    VAR(VCT_DESIRED, .name="VCT_DES", .fmt="%.1f", .unit="°", .max=50, .pid_mode=MODE_23, .pid=0xffff8204);
    /* Rear wheel speeds from CAN 0x4B0: raw u16, unit not documented in pid.md */
    VAR(VSS_RL, .fmt="%5.0f", .max=65535, .pid_mode=MODE_23, .pid=0xffff6a8a, .sample_group=2, .pid_size=16);
    VAR(VSS_RR, .fmt="%5.0f", .max=65535, .pid_mode=MODE_23, .pid=0xffff6a8c, .sample_group=2, .pid_size=16);
    VAR(IPW_TRANSIENT, .name="IPW_TIPIN", .fmt="%.1f", .unit="%", .max=50, .pid_mode=MODE_23, .pid=0xffff75a8, .sample_group=3);
    VAR(DBW_TQ_DRIVER, .name="TQ_DRIVER", .fmt="%.1f", .unit="Nm", .max=250, .pid_mode=MODE_23, .pid=0xffff3858);
    VAR(DBW_TQ_FINAL, .name="TQ_FINAL", .fmt="%.1f", .unit="Nm", .max=250, .pid_mode=MODE_23, .pid=0xffff38f4);
    VAR(DBW_TQ_EST, .name="TQ_EST", .fmt="%.1f", .unit="Nm", .max=250, .pid_mode=MODE_23, .pid=0xffff6ff4);
    VAR(DBW_TQ_IND, .name="TQ_IND", .fmt="%.1f", .unit="Nm", .max=300, .pid_mode=MODE_23, .pid=0xffff706c);
    VAR(DBW_BMEP, .name="BMEP", .fmt="%.0f", .unit="kPa", .max=1500, .pid_mode=MODE_23, .pid=0xffff3850);
    /* DFCO fuel multiplier: 1.0 nominal, 0 = fuel cut, ramps back to 1.0 after the cut */
    VAR(DFCO_MULT, .name="DFCO_MULT", .fmt="%.2f", .max=1, .pid_mode=MODE_23, .pid=0xffff7560);
    VAR(DSC_TQ_LIMIT, .name="DSC_LIMIT", .fmt="%.1f", .unit="Nm", .max=250, .pid_mode=MODE_23, .pid=0xffff7024);
    VAR(DSC_TQ_REQ, .name="DSC_REQ", .fmt="%.1f", .max=250, .pid_mode=MODE_23, .pid=0xffff6a3c);

    /* ---- 14point7 Spartan 3 wideband, sourced from CAN ID 0x400, shared across dashboards ---- */
    VAR(SPARTAN_STATUS, .name="SP_STAT", .fmt="%1.0f", .max=4, .simu_incr=1);
    VAR(SPARTAN_TEMP, .name="SP_TEMP", .fmt="%3.0f", .unit="°C", .max=900, .simu_incr=10);
    VAR(SPARTAN_LAMBDA, .name="LSU49", .fmt="%.2f", .unit="L", .min=0.5, .center=1.0, .max=2.0, .simu_incr=0.001, .pid_size=16);
    get_var(SPARTAN_LAMBDA)->warn_over=1.05;
    get_var(SPARTAN_LAMBDA)->warn_below=0.82;
    VAR(SP_LED, .name="SP_READY", .fmt="%1.0f", .max=1, .simu_incr=0, .pid_size=1, .torecord=0, .type=STATUS);

    /* ---- Alternative wideband values received from /dev/ttyPI ---- */
    VAR(SPARTAN_LAMBDA_A, .name="LSU49_A", .fmt="%.3f", .unit="L", .min=0.5, .center=1.0, .max=2.0, .simu_incr=0.001, .pid_size=16);
    VAR(SPARTAN_HEATER_A, .name="SP_HEATER_A", .fmt="%1.0f", .max=2, .simu_incr=1, .type=STATUS);
    VAR(SP_LED_A, .name="SP_RDY_A", .fmt="%1.0f", .max=1, .simu_incr=0, .pid_size=1, .torecord=0, .type=STATUS);

    /* ---- Vehicle speed from GPS, sourced from gpsd via thread_gps, shared across dashboards ---- */
    VAR(VGPS, .fmt="%3.f", .unit="km/h", .max=220);
    VAR(VGPS2, .fmt="%3.f", .unit="km/h", .max=220, .simu_incr=0);
    get_var(VGPS2)->simulation_enabled=false;
    VAR(GPS_LAT, .name="LAT", .fmt="%.10f", .unit="°", .min=-90, .max=90, .simu_incr=0.0001);
    VAR(GPS_LONG, .name="LONG", .fmt="%.10f", .unit="°", .min=-180, .max=180, .simu_incr=0.0001);
    VAR(GPS_ALT, .name="ALT", .fmt="%4.0f", .unit="m", .min=-500, .max=9000, .simu_incr=1);

    /* ---- WT901C IMU from /dev/ttyAccelero via thread_imu, relative to the calibrated mounting position ---- */
    VAR(IMU_ROLL, .name="ROLL", .fmt="%.1f", .unit="°", .min=-180, .max=180, .pid_size=16);
    VAR(IMU_PITCH, .name="PITCH", .fmt="%.1f", .unit="°", .min=-90, .max=90, .pid_size=16);
    VAR(IMU_YAW, .name="YAW", .fmt="%.1f", .unit="°", .min=-180, .max=180, .pid_size=16);
    VAR(IMU_ACC_X, .name="ACC_X", .fmt="%.2f", .unit="g", .min=-2, .max=2, .simu_incr=0.01, .pid_size=16);
    VAR(IMU_ACC_Y, .name="ACC_Y", .fmt="%.2f", .unit="g", .min=-2, .max=2, .simu_incr=0.01, .pid_size=16);
    VAR(IMU_ACC_Z, .name="ACC_Z", .fmt="%.2f", .unit="g", .min=-2, .max=2, .simu_incr=0.01, .pid_size=16);
    VAR(IMU_GYRO_X, .name="GYRO_X", .fmt="%.0f", .unit="°/s", .min=-500, .max=500, .simu_incr=1, .pid_size=16);
    VAR(IMU_GYRO_Y, .name="GYRO_Y", .fmt="%.0f", .unit="°/s", .min=-500, .max=500, .simu_incr=1, .pid_size=16);
    VAR(IMU_GYRO_Z, .name="GYRO_Z", .fmt="%.0f", .unit="°/s", .min=-500, .max=500, .simu_incr=1, .pid_size=16);

    /* ---- Odometer: pulses of CAN 0x420 byte 1 (0.2 m each) accumulated by thread_can, not persisted across runs ---- */
    VAR(ODO, .fmt="%.1f", .unit="km", .max=999999, .simu_incr=0.001);
}

#pragma GCC diagnostic pop

/* Vars not polled over PID (derived, CAN-push, GPS, IMU...): iterated explicitly for timeout, simulation and recording. */
const int extra_var_ids[] = {CC, SPARTAN_STATUS, SPARTAN_TEMP, SPARTAN_LAMBDA, SPARTAN_LAMBDA_A, SPARTAN_HEATER_A, VGPS, GPS_LAT, GPS_LONG, GPS_ALT, VGPS2,
                             IMU_ROLL, IMU_PITCH, IMU_YAW, IMU_ACC_X, IMU_ACC_Y, IMU_ACC_Z, IMU_GYRO_X, IMU_GYRO_Y, IMU_GYRO_Z, ODO};
const int nb_extra_var_ids = sizeof(extra_var_ids) / sizeof(extra_var_ids[0]);

_vars * get_var(int id)
{

    if(vars[id]->formatted_refreshed != vars[id]->refreshed || vars[id]->formatted_value != vars[id]->value) {
        if(id == GEAR && vars[id]->value < 0.0) snprintf(vars[id]->str, sizeof(vars[id]->str), "-");
        else if(vars[id]->refreshed > 0) {
            snprintf(vars[id]->str, sizeof(vars[id]->str), vars[id]->fmt, vars[id]->value);
            /* Tiny negative values round to "-0.00": drop the sign so the display doesn't flicker. */
            char *sign = vars[id]->str + strspn(vars[id]->str, " ");
            if(sign[0] == '-' && sign[1] != '\0' && sign[strspn(sign + 1, "0.") + 1] == '\0')
                memmove(sign, sign + 1, strlen(sign));
        }
        else snprintf(vars[id]->str, sizeof(vars[id]->str), "-");
        vars[id]->formatted_refreshed = vars[id]->refreshed;
        vars[id]->formatted_value = vars[id]->value;
    }



    return vars[id];
}

_vars * find_var(int pid)
{
    int i;
    for(i=0;i<=PID_LAST;i++)
    {
        if(vars[i]->pid==pid)
        {
           // printf("Found 0x%x %s\n",vars[i]->pid,vars[i]->name);
            return vars[i];
            break;
        }
        else
        {
           // printf("NOT Found %d 0x%x 0x%x %s\n",i,pid,vars[i]->pid,vars[i]->name);
        }

    }

    return NULL;
}


void refresh_pid(_vars *v)
{
    struct timespec spec;
    clock_gettime(CLOCK_MONOTONIC,&spec);
    uint64_t lastupdate=spec.tv_sec*1000+round(spec.tv_nsec/1000000);

    v->lastupdate=lastupdate;
    v->refreshed=v->refreshed+1;


   /* if(v->id==KNOCKR)
    {
        fprintf(stderr,"RX %s\n", v->name);
    }*/

}

static uint64_t maximum(uint64_t n, ...) {
    if (n <= 0) {
        return 0; // ou une autre valeur d'erreur
    }

    va_list args;
    va_start(args, n);

    uint64_t max = va_arg(args, uint64_t);

    for(int i = 1; i < n; i++) {
        uint64_t val = va_arg(args, uint64_t);
        if(val > max) {
            max = val;
        }
    }

    va_end(args);
    return max;
}

void update_calculated_values()
{
    _vars *fuel_system=get_var(FUELSYS);
    _vars *closed_loop=get_var(CLOSED_LOOP);
    int fuel_system_state=(int)fuel_system->value;
    closed_loop->value=(fuel_system_state==CLOSED || fuel_system_state==CL_FAIL) ? 1.0 : 0.0;
    closed_loop->lastupdate=fuel_system->lastupdate;
    closed_loop->refreshed++;

    _vars *sccs_voltage = vars[SCCS_V];
    _vars *cruise_control = vars[CC];
    if(sccs_voltage->refreshed == 0) {
        cruise_control->refreshed = 0;
    }
    else {
        double cc_value;
        if(sccs_voltage->value < 0.55) cc_value = CC_ON_OFF;
        else if(sccs_voltage->value < 2.10) cc_value = CC_CANCEL;
        else if(sccs_voltage->value < 3.65) cc_value = CC_SET;
        else if(sccs_voltage->value < 4.60) cc_value = CC_RES;
        else cc_value = CC_NORMAL;

        if(cruise_control->refreshed == 0 || cruise_control->value != cc_value) {
            cruise_control->value = cc_value;
            cruise_control->refreshed++;
        }
        cruise_control->lastupdate = sccs_voltage->lastupdate;
    }

    _vars *injdutyv;

    _vars *rpm;
    _vars *fuel_pw;


    injdutyv=get_var(INJDUTYCYCLE);
    rpm=get_var(RPM);
    fuel_pw=get_var(FUEL_PW);

    injdutyv->value=(rpm->value*fuel_pw->value)/1200.0;
    injdutyv->lastupdate=maximum(2,rpm->lastupdate,fuel_pw->lastupdate);
    injdutyv->refreshed++;

    _vars *ft;
    _vars *ltft;
    _vars *stft;

    ft=get_var(FT);
    ltft=get_var(LTFT);
    stft=get_var(STFT);

    ft->value=(ltft->value+stft->value);
    ft->lastupdate=maximum(2,ltft->lastupdate,stft->lastupdate);
    ft->refreshed++;

    _vars *fan1;
    _vars *fan2;
    _vars *fan3;
    _vars *fan;


    fan=get_var(FAN);
    fan1=get_var(FAN1);
    fan2=get_var(FAN2);
    fan3=get_var(FAN3);


    if(fan1->value==0.0 && fan2->value == 0.0 &&  fan3->value == 0.0)
    {
        fan->value=FAN_OFF;
    }
    else if(fan1->value==1.0 && fan2->value == 0.0 &&  fan3->value == 0.0)
    {
        fan->value=FAN_LOW;
    }
    else if(fan1->value==1.0 && fan2->value == 0.0 &&  fan3->value == 1.0)
    {
        fan->value=FAN_MED;
    }
    else if(fan1->value==0.0 && fan2->value == 1.0 &&  fan3->value == 1.0)
    {
        fan->value=FAN_FULL;
    }
    fan->lastupdate=maximum(3,fan1->lastupdate,fan2->lastupdate,fan3->lastupdate);
    fan->refreshed++;


    _vars *in_gear = vars[INGEAR_SW];
    _vars *vss = vars[VSS];
    _vars *gear = vars[GEAR];
    double gear_value;
    double speed_rpm_ratio;

    if(in_gear->value <= 0.0 || vss->value <= 0.0 || rpm->value <= 0.0) {
        gear_value = 0.0;
    }
    else {
        speed_rpm_ratio = 100.0 * vss->value / rpm->value / 1.07;
        if(speed_rpm_ratio < 0.832396) gear_value = 1.0;
        else if(speed_rpm_ratio < 1.3842075) gear_value = 2.0;
        else if(speed_rpm_ratio < 1.9854687) gear_value = 3.0;
        else if(speed_rpm_ratio < 2.613525) gear_value = 4.0;
        else if(speed_rpm_ratio < 3.0890465) gear_value = 5.0;
        else if(speed_rpm_ratio < 3.6657682) gear_value = 6.0;
        else gear_value = -1.0;
    }

    if(gear->refreshed == 0 || gear->value != gear_value) {
        gear->value = gear_value;
        gear->lastupdate = maximum(3, rpm->lastupdate, in_gear->lastupdate, vss->lastupdate);
        gear->refreshed++;
    }

    const int spartan_status_ids[] = {SPARTAN_STATUS, SPARTAN_HEATER_A};
    const int spartan_led_ids[] = {SP_LED, SP_LED_A};
    const double spartan_ready_values[] = {3.0, 2.0};
    for(int i = 0; i < 2; i++) {
        _vars *spartan_status = vars[spartan_status_ids[i]];
        _vars *sp_led = vars[spartan_led_ids[i]];

        if(spartan_status->refreshed == 0) {
            sp_led->refreshed = 0;
        }
        else {
            double sp_led_value = spartan_status->value == spartan_ready_values[i] ? 1.0 : 0.0;
            if(sp_led->refreshed == 0 || sp_led->value != sp_led_value) {
                sp_led->value = sp_led_value;
                sp_led->lastupdate = spartan_status->lastupdate;
                sp_led->refreshed++;
            }
        }
    }

}


