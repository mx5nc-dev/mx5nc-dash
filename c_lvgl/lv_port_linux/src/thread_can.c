#ifndef _DEFAULT_SOURCE
#define _DEFAULT_SOURCE /* needed for usleep() */
#endif

#include <pthread.h>
#include "thread_affinity.h"

#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <unistd.h>
#include <assert.h>

#include <string.h>

#include <net/if.h>
#include <sys/ioctl.h>
#include <sys/socket.h>

#include <linux/can.h>
#include <linux/can/raw.h>

#include <stdarg.h>

#include "thread_can.h"
#include "thread_dtc.h"
#include "vars.h"

pthread_t th_can;
pthread_t th_can_tx;
pthread_t th_pid_timeout;

static pthread_mutex_t mode23_mutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t mode23_condition = PTHREAD_COND_INITIALIZER;
static _vars * mode23_pending;
static uint64_t mode23_expires_at;
static uint64_t mode23_resume_at;

/* Mode 23 answers carry no address echo: the recovery must outlast a late answer, or it would be attributed to the next request. */
#define MODE23_TIMEOUT_MS 100
#define MODE23_RECOVERY_MS 100

/* Pause after each request, in microseconds. */
#define TX_DELAY_OBD2_US 870
#define TX_DELAY_MODE22_US 2000
#define TX_DELAY_MODE23_US 2000
#define TX_DELAY_SWEEP_US 2000

#define ODO_CAN_ID 0x420
#define ODO_PULSE_KM 0.0002 /* 0.2 m per pulse */
#define ODO_COUNTER_CYCLE 255 /* byte 1 counts 0..254 then wraps; 0xFF = invalid sample */
#define ODO_COUNTER_INVALID 0xFF

/* Only called from thread_can; a gap of more than 254 pulses (51 m) between two frames would be lost. */
static void odometer_update(uint8_t counter)
{
    static bool has_previous;
    static uint8_t previous;
    static uint64_t pulses;

    if(counter == ODO_COUNTER_INVALID) return;
    if(has_previous) pulses += (counter + ODO_COUNTER_CYCLE - previous) % ODO_COUNTER_CYCLE;
    previous = counter;
    has_previous = true;

    _vars * odometer = vars[ODO];
    odometer->value = pulses * ODO_PULSE_KM;
    refresh_pid(odometer);
    acquisition_debug_log("CANRAW", odometer);
}

static uint64_t mode23_now_ms(void)
{
    struct timespec now;
    clock_gettime(CLOCK_MONOTONIC, &now);
    return (uint64_t)now.tv_sec * 1000 + now.tv_nsec / 1000000;
}

static void fail_mode23_request(uint64_t now)
{
    if(mode23_pending == NULL) return;

    if(acquisition_debug_is_enabled()) {
        fprintf(stderr, "CAN23 timeout %s; retry after %d ms\n",
                mode23_pending->name, MODE23_RECOVERY_MS);
    }
    mode23_pending = NULL;
    mode23_resume_at = now + MODE23_RECOVERY_MS;
    pthread_cond_signal(&mode23_condition);
}

static void expire_mode23_request(uint64_t now)
{
    if(mode23_pending != NULL && now >= mode23_expires_at) fail_mode23_request(now);
}

static void build_mode23_request(struct can_frame * frame, const _vars * variable)
{
    uint32_t address = (uint32_t)variable->pid;
    memset(frame, 0, sizeof(*frame));
    frame->can_id = 0x7e0;
    frame->can_dlc = 8;
    frame->data[0] = 7;
    frame->data[1] = 0x23;
    frame->data[2] = (address >> 24) & 0xff;
    frame->data[3] = (address >> 16) & 0xff;
    frame->data[4] = (address >> 8) & 0xff;
    frame->data[5] = address & 0xff;
    frame->data[7] = 4;
}

static int send_mode23_request(int socket_fd, const struct can_frame * frame, _vars * variable)
{
    pthread_mutex_lock(&mode23_mutex);
    uint64_t now = mode23_now_ms();
    expire_mode23_request(now);
    if(mode23_pending != NULL || now < mode23_resume_at) {
        pthread_mutex_unlock(&mode23_mutex);
        return 0;
    }

    mode23_pending = variable;
    mode23_expires_at = now + MODE23_TIMEOUT_MS;
    if(write(socket_fd, frame, sizeof(*frame)) != sizeof(*frame)) {
        mode23_pending = NULL;
        pthread_mutex_unlock(&mode23_mutex);
        return -1;
    }

    struct timespec deadline;
    clock_gettime(CLOCK_REALTIME, &deadline);
    deadline.tv_sec += MODE23_TIMEOUT_MS / 1000;
    deadline.tv_nsec += (MODE23_TIMEOUT_MS % 1000) * 1000000L;
    if(deadline.tv_nsec >= 1000000000) {
        deadline.tv_sec++;
        deadline.tv_nsec -= 1000000000;
    }
    while(mode23_pending != NULL) {
        if(pthread_cond_timedwait(&mode23_condition, &mode23_mutex, &deadline) != 0) break;
    }
    /* Close the request as soon as the wait ends, so mode 23 is not left blocked until its expiry. */
    if(mode23_pending != NULL) fail_mode23_request(mode23_now_ms());
    pthread_mutex_unlock(&mode23_mutex);
    return 1;
}

static bool receive_mode23_response(const struct can_frame * frame)
{
    if(frame->can_dlc < 6 || frame->data[0] != 5 || frame->data[1] != 0x63) return false;

    pthread_mutex_lock(&mode23_mutex);
    expire_mode23_request(mode23_now_ms());
    _vars * variable = mode23_pending;
    if(variable == NULL) {
        pthread_mutex_unlock(&mode23_mutex);
        return false;
    }

    uint32_t bits = ((uint32_t)frame->data[2] << 24) |
                    ((uint32_t)frame->data[3] << 16) |
                    ((uint32_t)frame->data[4] << 8) | frame->data[5];
    if(variable->pid_size == 16) {
        variable->value = (double)(bits >> 16) * variable->scaling + variable->offset;
    }
    else {
        float value;
        memcpy(&value, &bits, sizeof(value));
        variable->value = value;
    }
    refresh_pid(variable);
    acquisition_debug_log("CAN23", variable);
    mode23_pending = NULL;
    pthread_cond_signal(&mode23_condition);
    pthread_mutex_unlock(&mode23_mutex);
    return true;
}

static void reject_mode23_request(const struct can_frame * frame)
{
    if(frame->can_dlc < 4 || frame->data[0] != 3 ||
       frame->data[1] != 0x7f || frame->data[2] != 0x23) return;

    pthread_mutex_lock(&mode23_mutex);
    expire_mode23_request(mode23_now_ms());
    if(mode23_pending != NULL && frame->data[3] != 0x78) {
        if(acquisition_debug_is_enabled()) {
            fprintf(stderr, "CAN23 rejected %s NRC=0x%02X\n", mode23_pending->name, frame->data[3]);
        }
        mode23_pending = NULL;
        pthread_cond_signal(&mode23_condition);
    }
    pthread_mutex_unlock(&mode23_mutex);
}


static void * thread_pid_timeout(void *arg)
{
    set_current_thread_affinity(1);
    struct timespec spec;

    uint64_t timeold=UINT64_MAX;

    int64_t delta;
    int64_t delta_persec=0;
    clock_gettime(CLOCK_MONOTONIC,&spec);
    uint64_t lastupdate=spec.tv_sec*1000+round(spec.tv_nsec/1000000);

    timeold=lastupdate;
    while(1)
    {
        clock_gettime(CLOCK_MONOTONIC,&spec);
        lastupdate=spec.tv_sec*1000+round(spec.tv_nsec/1000000);

        if(timeold!=UINT64_MAX)
            delta_persec=lastupdate-timeold; // for use in 1sec timer

        int i;
        for(i=0;i<=PID_LAST;i++)
        {
            if(vars[i]->lastupdate!=UINT64_MAX)
            {

                delta=lastupdate-vars[i]->lastupdate;
                if(delta>4600)
                {
                    vars[i]->refreshed=0;
                    vars[i]->persec=0;

/*

                    if(vars[i]->id==KNOCKR)
                    {
                        printf("KNOCKR timeout %lu %lu %lu\n",lastupdate,vars[i]->lastupdate,delta);
                    }*/
                }


                //printf("delta persec %ld\n",delta_persec);

                else if(delta_persec>=1000)
                {

                    //Generate PID per sec stats

                    vars[i]->persec=vars[i]->refreshed;
                    vars[i]->refreshed=1;

                   /* printf("%s:%d ",vars[i]->name,vars[i]->persec);
                    fflush(stdout);*/
                    timeold=lastupdate;
                }
            }

        }

        /* Spartan/GPS vars are excluded from the PID_LAST loops (not CAN-PID sourced),
         * but still need the same staleness timeout as regular PIDs. */
        for(int s = 0; s < nb_extra_var_ids; s++)
        {
            int spartan_id = extra_var_ids[s];
            if(vars[spartan_id]->lastupdate!=UINT64_MAX)
            {
                delta=lastupdate-vars[spartan_id]->lastupdate;
                if(delta>4600)
                {
                    vars[spartan_id]->refreshed=0;
                    vars[spartan_id]->persec=0;
                }
                else if(delta_persec>=1000)
                {
                    vars[spartan_id]->persec=vars[spartan_id]->refreshed;
                    vars[spartan_id]->refreshed=1;
                }
            }
        }

        /* thread_can() blocks in read() when no frame arrives at all, so it stops calling
         * update_calculated_values(); recompute derived vars (SP_LED, GEAR, FAN...) here too. */
        update_calculated_values();

        /*
        if(delta_persec>=1000)
        {
            printf("\n");
        }*/
        usleep(250000);

    }

    return NULL;
}

static void * thread_can_tx(void *arg)
{
    set_current_thread_affinity(1);
    _vars *v;

    printf("Entering %s\n",__FUNCTION__ );



    int s;

    if ((s = socket(PF_CAN, SOCK_RAW, CAN_RAW)) < 0) {
       perror("Socket CAN TX");
         return NULL;
    }


    struct ifreq ifr;

    strcpy(ifr.ifr_name, "can0" );
    ioctl(s, SIOCGIFINDEX, &ifr);

    struct sockaddr_can addr;

    memset(&addr, 0, sizeof(addr));
	addr.can_family = AF_CAN;
	addr.can_ifindex = ifr.ifr_ifindex;


	if (bind(s, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
		perror("Bind CAN TX");
        return NULL;
	}



    struct can_frame frame;
    struct timespec t0;
    struct timespec tnow;
    clock_gettime(CLOCK_MONOTONIC,&t0);
    clock_gettime(CLOCK_MONOTONIC,&tnow);
    uint32_t nb_pids_tx=0;
    uint32_t nb_pids_tx_errors=0;
    int sleep_val;
    int sample_group=0;
    while(1)
    {
        //printf("%s loop\n",__FUNCTION__ );

        int i;

        for(i=0;i<NB_VARS;i++)
        {

            if(vars[i]!=NULL)
            {
                if(dtc_tx_poll(s))
                {
                    usleep(5000);
                    continue;
                }

                v=vars[i];
                //lv_log("Var %s\n",v->name);

                if(v->pid != 0x0 )
                {

                    if(v->pid_mode==OBD2)
                    {
                        frame.can_id = 0x7e0;
                        frame.can_dlc = 8;
                        memset(frame.data,0,8);
                        frame.data[0]=2;
                        frame.data[1]=1;
                        frame.data[2]=v->pid;

                        sleep_val=TX_DELAY_OBD2_US;

                    }
                    else if(v->pid_mode==MODE_22)
                    {

                        frame.can_id = 0x7e0;
                        frame.can_dlc = 8;
                        memset(frame.data,0,8);
                        frame.data[0]=3;
                        frame.data[1]=0x22;
                        frame.data[2]=(v->pid>>8)&0xff;
                        frame.data[3]=v->pid&0xff;

                        sleep_val=TX_DELAY_MODE22_US;


                       /* if(v->id==KNOCKR)
                        {
                            fprintf(stderr,"%02d TX %s\n",v->id, v->name);
                        }*/

                    }
                    else if(v->pid_mode==MODE_23)
                    {
                        build_mode23_request(&frame, v);



                        sleep_val=TX_DELAY_MODE23_US;


                       /* if(v->id==KNOCKR)
                        {
                            fprintf(stderr,"%02d TX %s\n",v->id, v->name);
                        }*/

                    }

                    if(((sample_group)%(v->sample_group))==0)
                    {
                        if(v->pid_mode == MODE_23) {
                            int result = send_mode23_request(s, &frame, v);
                            if(result < 0) {
                                nb_pids_tx_errors++;
                                perror("Write CAN23");
                            }
                            else if(result > 0) {
                                nb_pids_tx++;
                                usleep(sleep_val);
                            }
                            continue;
                        }
                        //printf("%s %d %d\n", v->name,v->sample_group,sample_group);
                        if (write(s, &frame, sizeof(struct can_frame)) != sizeof(struct can_frame)) {
                            nb_pids_tx_errors++;
                            perror("Write CAN");
                            fprintf(stderr,"%s\n", v->name);
                            usleep(100000);
                            continue;
                        }
                        else{
                            nb_pids_tx++;
                            usleep(sleep_val);
                        }
                    }

                }



            }


        }
        usleep(TX_DELAY_SWEEP_US);

        sample_group=(sample_group+1)%8;


       // printf("sample_group=%d\n",sample_group);

        clock_gettime(CLOCK_MONOTONIC,&tnow);
        int delta=(tnow.tv_sec*1000+round(tnow.tv_nsec/1000000)) - (t0.tv_sec*1000+round(t0.tv_nsec/1000000));
        if(delta>1000)
        {
            stats.nb_pids_tx_per_sec=nb_pids_tx;
            stats.nb_pids_tx_error_per_sec=nb_pids_tx_errors;

            //printf("nb_pids_tx=%u nb_pids_tx_errors=%u\n",stats.nb_pids_tx_per_sec,stats.nb_pids_tx_error_per_sec);

            nb_pids_tx_errors=0;
            nb_pids_tx=0;
            memcpy(&t0,&tnow, sizeof(struct timespec));
        }

    }


    return NULL;
}






static void * thread_can(void *arg)
{
    set_current_thread_affinity(1);
    _vars *v;
    _vars *vtmp;
    uint32_t nb_pids_rx=0;

    printf("Entering %s\n",__FUNCTION__ );


    struct timespec t0;
    struct timespec tnow;

    int s;

    if ((s = socket(PF_CAN, SOCK_RAW, CAN_RAW)) < 0) {
       perror("Socket CAN RX");
       can_ok=0;
         return NULL;
    }


    struct ifreq ifr;

    strcpy(ifr.ifr_name, "can0" );
    ioctl(s, SIOCGIFINDEX, &ifr);

    struct sockaddr_can addr;

    memset(&addr, 0, sizeof(addr));
	addr.can_family = AF_CAN;
	addr.can_ifindex = ifr.ifr_ifindex;


    struct can_filter rfilter[3];

    rfilter[0].can_id   = 0x7E8;
    rfilter[0].can_mask = CAN_SFF_MASK;
    rfilter[1].can_id   = SPARTAN_CAN_ID;
    rfilter[1].can_mask = CAN_SFF_MASK;
    rfilter[2].can_id   = ODO_CAN_ID;
    rfilter[2].can_mask = CAN_SFF_MASK;

    setsockopt(s, SOL_CAN_RAW, CAN_RAW_FILTER, &rfilter, sizeof(rfilter));


	if (bind(s, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
		perror("Bind CAN RX");
        can_ok=0;
        return NULL;
	}


    int nbytes,i;
    struct can_frame frame;
    int rx_pid;

    uint32_t raw_data;

    clock_gettime(CLOCK_MONOTONIC,&t0);
    clock_gettime(CLOCK_MONOTONIC,&tnow);
    while(1)
    {
        //printf("%s loop\n",__FUNCTION__ );

        nbytes = read(s, &frame, sizeof(struct can_frame));

        if (nbytes < 0) {
           perror("Read CAN RX");
           can_ok=0;
              return NULL;
       }

            if(frame.can_id == SPARTAN_CAN_ID && frame.can_dlc == 4) {
                /* Big-endian: Data[0..1]=Lambda*1000, Data[2]=LSU temp/10, Data[3]=status */
                uint16_t lambda_x1000 = ((uint16_t)frame.data[0] << 8) | frame.data[1];
                v = get_var(SPARTAN_LAMBDA);
                v->value = lambda_x1000 / 1000.0;
                refresh_pid(v);
                acquisition_debug_log("CANRAW", v);
                v = get_var(SPARTAN_TEMP);
                v->value = frame.data[2] * 10;
                refresh_pid(v);
                acquisition_debug_log("CANRAW", v);
                v = get_var(SPARTAN_STATUS);
                v->value = frame.data[3];
                refresh_pid(v);
                acquisition_debug_log("CANRAW", v);
                nb_pids_rx++;
                update_calculated_values();
                continue;
            }

     if(frame.can_id == ODO_CAN_ID) {
         if(frame.can_dlc >= 2) odometer_update(frame.data[1]);
         continue;
     }

     if(dtc_rx_frame(s, &frame)) continue;

     if(frame.can_id==0x7e8 && frame.can_dlc>=3 && frame.can_dlc<=8 &&
         frame.data[0]>=2 && frame.data[0]<=7 && frame.data[0]+1<=frame.can_dlc)
    {

       // printf("RX CAN\n");

        if(frame.data[1]==0x41)
        {
            rx_pid=frame.data[2];

            //printf("rx_pid=0x%x\n",rx_pid);

            v=find_var(rx_pid);
            if(v!=NULL)
            {
                if(frame.data[0] < (v->pid_size == 16 ? 4 : 3)) continue;
                if(v->pid_size==16)
                    raw_data=(frame.data[3]<<8)+frame.data[4];
                else
                    raw_data=frame.data[3];

                v->value=((double)raw_data)*v->scaling + v->offset;

                /*if(v==get_var(VPWR))
                {
                    printf("VPWR-%s=%f (s=%f o=%f)\n",v->name,v->value,v->scaling,v->offset);
                }*/


                refresh_pid(v);
                acquisition_debug_log("CANOBD", v);
                nb_pids_rx++;
            }

        }
        else if(frame.data[1]==0x62 && frame.data[0]>=3)
        {
            rx_pid=(frame.data[2]<<8)+frame.data[3];
            v=find_var(rx_pid);
            if(v!=NULL)
            {
                if(frame.data[0] < (v->pid_size == 16 ? 5 : 4)) continue;
                if(v->pid_size==16)
                    raw_data=(frame.data[4]<<8)+frame.data[5];
                else
                    raw_data=frame.data[4];

                if(v->is_signed && v->pid_size==16)
                    v->value=((double)(int16_t)raw_data)*v->scaling + v->offset;
                else
                    v->value=((double)raw_data)*v->scaling + v->offset;

                refresh_pid(v);
                acquisition_debug_log("CAN22", v);
                nb_pids_rx++;




                switch(v->id)
                {
                    case SW1:
                    vtmp=get_var(ACCS_SW);
                    vtmp->value=((uint32_t)v->value>>vtmp->bitpos)&1;
                    vtmp->lastupdate=v->lastupdate;
                    vtmp->refreshed++;

                    vtmp=get_var(BOO_SW);
                    vtmp->value=((uint32_t)v->value>>vtmp->bitpos)&1;
                    vtmp->lastupdate=v->lastupdate;
                    vtmp->refreshed++;

                    vtmp=get_var(INGEAR_SW);
                    vtmp->value=((uint32_t)v->value>>vtmp->bitpos)&1;
                    vtmp->lastupdate=v->lastupdate;
                    vtmp->refreshed++;

                    vtmp=get_var(PSP_SW);
                    vtmp->value=((uint32_t)v->value>>vtmp->bitpos)&1;
                    vtmp->lastupdate=v->lastupdate;
                    vtmp->refreshed++;

                    break;

                    case SW2:

                    vtmp=get_var(FAN1);
                    vtmp->value=((uint32_t)v->value>>vtmp->bitpos)&1;
                    vtmp->lastupdate=v->lastupdate;
                    vtmp->refreshed++;

                    vtmp=get_var(FAN2);
                    vtmp->value=((uint32_t)v->value>>vtmp->bitpos)&1;
                    vtmp->lastupdate=v->lastupdate;
                    vtmp->refreshed++;

                    vtmp=get_var(IMRC);
                    vtmp->value=((uint32_t)v->value>>vtmp->bitpos)&1;
                    vtmp->lastupdate=v->lastupdate;
                    vtmp->refreshed++;

                    vtmp=get_var(MIL_SW);
                    vtmp->value=((uint32_t)v->value>>vtmp->bitpos)&1;
                    vtmp->lastupdate=v->lastupdate;
                    vtmp->refreshed++;

                    break;

                    case SW3:

                    vtmp=get_var(FAN3);
                    vtmp->value=((uint32_t)v->value>>vtmp->bitpos)&1;
                    vtmp->lastupdate=v->lastupdate;
                    vtmp->refreshed++;

                    break;

                    case SW4:
                    vtmp=get_var(HIDET_SW);
                    vtmp->value=((uint32_t)v->value>>vtmp->bitpos)&1;
                    vtmp->lastupdate=v->lastupdate;
                    vtmp->refreshed++;

                    vtmp=get_var(LAMBDA_SW);
                    vtmp->value=((uint32_t)v->value>>vtmp->bitpos)&1;
                    vtmp->lastupdate=v->lastupdate;
                    vtmp->refreshed++;


                    break;

                    case SW5:

                    vtmp=get_var(IMTV);
                    vtmp->value=(((uint32_t)v->value)>>vtmp->bitpos)&1;
                    vtmp->lastupdate=v->lastupdate;
                    vtmp->refreshed++;

                    break;

                    case SW6:

                    vtmp=get_var(CPP_SW);
                    vtmp->value=(((uint32_t)v->value)>>vtmp->bitpos)&1;
                    vtmp->lastupdate=v->lastupdate;
                    vtmp->refreshed++;

                    vtmp=get_var(BPA_SW);
                    vtmp->value=(((uint32_t)v->value)>>vtmp->bitpos)&1;
                    vtmp->lastupdate=v->lastupdate;
                    vtmp->refreshed++;

                    vtmp=get_var(IDLE_SW);
                    vtmp->value=(((uint32_t)v->value)>>vtmp->bitpos)&1;
                    vtmp->lastupdate=v->lastupdate;
                    vtmp->refreshed++;

                    vtmp=get_var(PNP_SW);
                    vtmp->value=(((uint32_t)v->value)>>vtmp->bitpos)&1;
                    vtmp->lastupdate=v->lastupdate;
                    vtmp->refreshed++;

                    break;

                    case SW7:

                    vtmp=get_var(DSC_SW);
                    vtmp->value=(((uint32_t)v->value)>>vtmp->bitpos)&1;
                    vtmp->lastupdate=v->lastupdate;
                    vtmp->refreshed++;

                    break;

                }






            }

        }
        else if(frame.data[1]==0x63)
        {
            if(receive_mode23_response(&frame)) nb_pids_rx++;
        }
        else if(frame.data[1]==0x7f && frame.data[0]>=3 && frame.data[2]==0x23)
        {
            reject_mode23_request(&frame);
        }
        update_calculated_values();

    }
    clock_gettime(CLOCK_MONOTONIC,&tnow);
    int delta=(tnow.tv_sec*1000+round(tnow.tv_nsec/1000000)) - (t0.tv_sec*1000+round(t0.tv_nsec/1000000));
    if(delta>1000)
    {
        stats.nb_pids_rx_per_sec=nb_pids_rx;


        //printf("nb_pids_tx=%u nb_pids_tx_errors=%u\n",stats.nb_pids_tx_per_sec,stats.nb_pids_tx_error_per_sec);


        nb_pids_rx=0;
        memcpy(&t0,&tnow, sizeof(struct timespec));
    }


    }


    return NULL;
}

void start_thread_can()
{

    if (access("/sys/class/net/can0", F_OK) == 0) {


    system("sudo ip link set dev can0 type can bitrate 500000");
    system("sudo ip link set dev can0 txqueuelen 1000");
    system("sudo ip link set dev can0 up");



    pthread_create(&th_can_tx, NULL, (void *)thread_can_tx, NULL);
    pthread_detach(th_can_tx);


	pthread_create(&th_can, NULL, (void *)thread_can, NULL);
    pthread_detach(th_can);

    }

    else {
        can_ok=0;
}

pthread_create(&th_pid_timeout, NULL, (void *)thread_pid_timeout, NULL);
pthread_detach(th_pid_timeout);

}