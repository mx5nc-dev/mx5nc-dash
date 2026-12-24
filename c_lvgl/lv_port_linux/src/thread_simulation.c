#include <pthread.h>

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <assert.h>
#include <time.h>

#include "thread_simulation.h"
#include "thread_affinity.h"
#include "vars.h"

pthread_t th_simulation;

static void simulate_var(_vars * variable, bool update_binary)
{
    if(variable == NULL || !variable->simulation_enabled || variable->max <= variable->min) return;
    if(variable->pid_size == 1) {
        if(update_binary) {
            variable->value = rand() % 2;
            refresh_pid(variable);
        }
        return;
    }
    if(variable->simu_incr == 0.0) variable->simu_incr = (variable->max - variable->min) / 1000.0;
    double next_value = variable->value + variable->simu_incr;
    if(next_value >= variable->max) {
        variable->value = variable->max;
        variable->simu_incr = variable->simu_incr > 0.0 ? -variable->simu_incr : variable->simu_incr;
    } else if(next_value <= variable->min) {
        variable->value = variable->min;
        variable->simu_incr = variable->simu_incr < 0.0 ? -variable->simu_incr : variable->simu_incr;
    } else {
        variable->value = next_value;
    }
    refresh_pid(variable);
}


static void * thread_simulation(void *arg)
{
    set_current_thread_affinity(2);
    printf("Entering %s\n",__FUNCTION__ );

    //First wait if we receive data on CAN
    while(1)
    {
        usleep(500000);


        if(can_ok==0)
        {
            printf("No CAN, starting simulation mode\n");
            break;
        }
    }

    srand((unsigned int)time(NULL));
    unsigned int binary_cycle = 0;
    while(1)
    {
        bool update_binary = binary_cycle == 0;
        for(int id = 0; id <= PID_LAST; id++) simulate_var(vars[id], update_binary);
        /* Spartan/GPS vars are excluded from the PID_LAST loop (not simulated the same way as OBD2/Mode22 data) */
        for(int e = 0; e < nb_extra_var_ids; e++) simulate_var(vars[extra_var_ids[e]], update_binary);
        update_calculated_values();
        binary_cycle = (binary_cycle + 1) % 400;
        usleep(10000);

#if 0
        //printf("%s loop\n",__FUNCTION__ );

        // RPM - oscillate between 500-7000
        v=get_var(RPM);
        assert(v!=NULL);
        if((v->value > v->max) || (v->value< v->min))
            v->simu_incr=0-v->simu_incr;
        v->value = (v->value+v->simu_incr);
        refresh_pid(v);

        // VSS - oscillate between 0-200
        v=get_var(VSS);
        assert(v!=NULL);
        if((v->value > v->max) || (v->value< v->min))
            v->simu_incr=0-v->simu_incr;
        v->value = (v->value+v->simu_incr);
        refresh_pid(v);

        // ECT - Engine Coolant Temp oscillate between 60-120
        v=get_var(ECT);
        assert(v!=NULL);
        if((v->value > v->max) || (v->value< v->min))
            v->simu_incr=0-v->simu_incr;
        v->value = (v->value+v->simu_incr);
        refresh_pid(v);

        // OILT - Oil Temp oscillate between 60-120
        v=get_var(OILT);
        assert(v!=NULL);
        if((v->value > v->max) || (v->value< v->min))
            v->simu_incr=0-v->simu_incr;
        v->value = (v->value+v->simu_incr);
        refresh_pid(v);

        // OILP - Oil Pressure oscillate between 0-100
        v=get_var(OILP);
        assert(v!=NULL);
        if((v->value > v->max) || (v->value< v->min))
            v->simu_incr=0-v->simu_incr;
        v->value = (v->value+v->simu_incr);
        refresh_pid(v);

        // FT - Fuel Trim oscillate between -20-20
        v=get_var(FT);
        assert(v!=NULL);
        if((v->value > v->max) || (v->value< v->min))
            v->simu_incr=0-v->simu_incr;
        v->value = (v->value+v->simu_incr);
        refresh_pid(v);

        // MAP - Manifold Absolute Pressure oscillate between 0-100
        v=get_var(MAP);
        assert(v!=NULL);
        if((v->value > v->max) || (v->value< v->min))
            v->simu_incr=0-v->simu_incr;
        v->value = (v->value+v->simu_incr);
        refresh_pid(v);

        // MAF - Mass Air Flow oscillate between 0-500
        v=get_var(MAF);
        assert(v!=NULL);
        if((v->value > v->max) || (v->value< v->min))
            v->simu_incr=0-v->simu_incr;
        v->value = (v->value+v->simu_incr);
        refresh_pid(v);

        // KNOCKR - Knock Retard oscillate between -20-20
        v=get_var(KNOCKR);
        assert(v!=NULL);
        if((v->value > v->max) || (v->value< v->min))
            v->simu_incr=0-v->simu_incr;
        v->value = (v->value+v->simu_incr);
        refresh_pid(v);

        // INJDUTYCYCLE - Injector Duty Cycle oscillate between 0-100
        v=get_var(INJDUTYCYCLE);
        assert(v!=NULL);
        if((v->value > v->max) || (v->value< v->min))
            v->simu_incr=0-v->simu_incr;
        v->value = (v->value+v->simu_incr);
        refresh_pid(v);

        // FUELSYS - Fuel System status (fixed values)
        v=get_var(FUELSYS);
        assert(v!=NULL);
        v->value = 1.0;  // Closed loop
        refresh_pid(v);

        // EQ_RAT11 - Equivalence Ratio oscillate
        v=get_var(EQ_RAT11);
        assert(v!=NULL);
        if((v->value > v->max) || (v->value< v->min))
        {
            v->simu_incr=0-v->simu_incr;
        }
        v->value = (v->value+v->simu_incr);
        refresh_pid(v);

        // STFT - Short Term Fuel Trim oscillate between -20-20
        v=get_var(STFT);
        assert(v!=NULL);
        if((v->value > v->max) || (v->value< v->min))
        {
            v->simu_incr=0-v->simu_incr;
        }
        v->value = (v->value+v->simu_incr);
        refresh_pid(v);

        // LTFT - Long Term Fuel Trim oscillate between -20-20
        v=get_var(LTFT);
        assert(v!=NULL);
        if((v->value > v->max) || (v->value< v->min))
        {
            v->simu_incr=0-v->simu_incr;
        }
        v->value = (v->value+v->simu_incr);
        refresh_pid(v);

        // IAT - Intake Air Temp oscillate between 20-100
        v=get_var(IAT);
        assert(v!=NULL);
        if((v->value > v->max) || (v->value< v->min))
            v->simu_incr=0-v->simu_incr;
        v->value = (v->value+v->simu_incr);
        refresh_pid(v);

        // TP - Throttle Position oscillate between 0-100
        v=get_var(TP);
        assert(v!=NULL);
        if((v->value > v->max) || (v->value< v->min))
            v->simu_incr=0-v->simu_incr;
        v->value = (v->value+v->simu_incr);
        refresh_pid(v);

        // SPARKADV - Spark Advance oscillate between 0-40
        v=get_var(SPARKADV);
        assert(v!=NULL);
        if((v->value > v->max) || (v->value< v->min))
            v->simu_incr=0-v->simu_incr;
        v->value = (v->value+v->simu_incr);
        refresh_pid(v);

        // FUEL_PW - Fuel Pulse Width oscillate between 1-20
        v=get_var(FUEL_PW);
        assert(v!=NULL);
        if((v->value > v->max) || (v->value< v->min))
            v->simu_incr=0-v->simu_incr;
        v->value = (v->value+v->simu_incr);
        refresh_pid(v);

        // APP - Absolute Pedal Position oscillate between 0-100
        v=get_var(APP);
        assert(v!=NULL);
        if((v->value > v->max) || (v->value< v->min))
        {
            v->simu_incr=0-v->simu_incr;
        }
        v->value = (v->value+v->simu_incr);
        refresh_pid(v);

        // GEAR - Gear selection (cycle through gears)
        v=get_var(GEAR);
        assert(v!=NULL);
        v->value = (int)v->value;
        if(v->value < 1 || v->value > 6) v->value = 1;
        // Increment gear every 50 cycles (500ms / 10ms)
        static int gear_cycle = 0;
        if(++gear_cycle > 50) {
            v->value = (v->value >= 6) ? 1 : v->value + 1;
            gear_cycle = 0;
        }
        refresh_pid(v);

        // IDLE_SW - Idle Switch (fixed)
        v=get_var(IDLE_SW);
        assert(v!=NULL);
        v->value = 0;
        refresh_pid(v);

        // PNP_SW - Park/Neutral Switch (fixed)
        v=get_var(PNP_SW);
        assert(v!=NULL);
        v->value = 0;
        refresh_pid(v);

        // BOO_SW - Brake Override Switch (fixed)
        v=get_var(BOO_SW);
        assert(v!=NULL);
        v->value = 0;
        refresh_pid(v);

        // INGEAR_SW - In Gear Switch (fixed)
        v=get_var(INGEAR_SW);
        assert(v!=NULL);
        v->value = 1;
        refresh_pid(v);

        // PSP_SW - Power Steering Pressure Switch (fixed)
        v=get_var(PSP_SW);
        assert(v!=NULL);
        v->value = 0;
        refresh_pid(v);

        // HIDET_SW - High Desaturation Detection (toggle slowly)
        v=get_var(HIDET_SW);
        assert(v!=NULL);
        static int hidet_cycle = 0;
        v->value = (++hidet_cycle > 100) ? 1.0 : 0.0;
        if(hidet_cycle > 200) hidet_cycle = 0;
        refresh_pid(v);

        // LAMBDA_SW - Lambda Switch (fixed)
        v=get_var(LAMBDA_SW);
        assert(v!=NULL);
        v->value = 1;
        refresh_pid(v);

        // FAN1, FAN2, FAN3 - Fan Status (fixed)
        v=get_var(FAN1);
        assert(v!=NULL);
        v->value = 0;
        refresh_pid(v);

        v=get_var(FAN2);
        assert(v!=NULL);
        v->value = 0;
        refresh_pid(v);

        v=get_var(FAN3);
        assert(v!=NULL);
        v->value = 0;
        refresh_pid(v);

        // FAN - Main Fan (fixed)
        v=get_var(FAN);
        assert(v!=NULL);
        v->value = 0;
        refresh_pid(v);

        // IMRC - Intake Manifold Runner Control (fixed)
        v=get_var(IMRC);
        assert(v!=NULL);
        v->value = 0;
        refresh_pid(v);

        // IMTV - Intake Manifold Tuning Valve (fixed)
        v=get_var(IMTV);
        assert(v!=NULL);
        v->value = 0;
        refresh_pid(v);

        // CAT11_DSD - Catalyst Desired oscillate between 400-700
        v=get_var(CAT11_DSD);
        assert(v!=NULL);
        if((v->value > v->max) || (v->value< v->min))
            v->simu_incr=0-v->simu_incr;
        v->value = (v->value+v->simu_incr);
        refresh_pid(v);

        // ETC_DSD_DEG - ETC Desired Degree oscillate between 0-100
        v=get_var(ETC_DSD_DEG);
        assert(v!=NULL);
        if((v->value > v->max) || (v->value< v->min))
            v->simu_incr=0-v->simu_incr;
        v->value = (v->value+v->simu_incr);
        refresh_pid(v);

        // ETC_ACT_DEG - ETC Actual Degree oscillate between 0-100
        v=get_var(ETC_ACT_DEG);
        assert(v!=NULL);
        if((v->value > v->max) || (v->value< v->min))
            v->simu_incr=0-v->simu_incr;
        v->value = (v->value+v->simu_incr);
        refresh_pid(v);

        // IDLE - Idle Status (fixed)
        v=get_var(IDLE);
        assert(v!=NULL);
        v->value = 0;
        refresh_pid(v);

        // VT_ACT - Variable Timing Actual oscillate between 0-40
        v=get_var(VT_ACT);
        assert(v!=NULL);
        if((v->value > v->max) || (v->value< v->min))
            v->simu_incr=0-v->simu_incr;
        v->value = (v->value+v->simu_incr);
        refresh_pid(v);

        // LOAD_CALC - Calculated Load oscillate between 0-100
        v=get_var(LOAD_CALC);
        assert(v!=NULL);
        if((v->value > v->max) || (v->value< v->min))
            v->simu_incr=0-v->simu_incr;
        v->value = (v->value+v->simu_incr);
        refresh_pid(v);

        // EQ_RAT_DSD - Equivalence Ratio Desired oscillate
        v=get_var(EQ_RAT_DSD);
        assert(v!=NULL);
        if((v->value > v->max) || (v->value< v->min))
            v->simu_incr=0-v->simu_incr;
        v->value = (v->value+v->simu_incr);
        refresh_pid(v);

        update_calculated_values();
        usleep(10000); //10ms
#endif
    }


    return NULL;
}

void start_thread_simulation()
{
	pthread_create(&th_simulation, NULL, (void *)thread_simulation, NULL);
    pthread_detach(th_simulation);
}