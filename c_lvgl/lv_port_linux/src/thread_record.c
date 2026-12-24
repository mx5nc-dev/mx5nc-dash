#define _DEFAULT_SOURCE /* needed for usleep() */

#include "thread_record.h"

#include <errno.h>
#include <pthread.h>
#include "thread_affinity.h"
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

#include "navbar.h"
#include "thread_usb.h"
#include "vars.h"

static pthread_t record_thread;
static int restart_rec;

void restart_record(void)
{
    record_enabled = 0;
    restart_rec = 1;
}

static void * thread_record(void * arg)
{
    set_current_thread_affinity(1);
    LV_UNUSED(arg);
    char recording = 0;
    FILE * frec = NULL;
    char filename[1024];
    char strdate[20];
    uint32_t sample = 0;
    double t0d = 0.0;

    while(1) {
        if(record_enabled == 1 && recording == 0) {
            printf("START RECORD\n");
            recording = 1;
            restart_rec = 0;

            memset(filename, 0, sizeof(filename));
            memset(strdate, 0, sizeof(strdate));

            time_t now;
            time(&now);
            struct tm * tm_info = localtime(&now);
            strftime(strdate, sizeof(strdate), "%Y%m%d-%H%M%S", tm_info);

            if(write_usb_enable == 1) {
                char usb_mount_point[256];
                usb_get_mount_point(usb_mount_point, sizeof(usb_mount_point));
                sprintf(filename, "%s/record_%s.csv", usb_mount_point, strdate);
            }
            else
                sprintf(filename, "/data/record_%s.csv", strdate);

            frec = fopen(filename, "w");
            if(frec == NULL) {
                int error = errno;
                fprintf(stderr, "CSV record open failed: %s (errno %d: %s)\n", filename, error, strerror(error));
                recording = 0;
                record_enabled = 0;
            }
            else {
                struct timespec t0;
                clock_gettime(CLOCK_MONOTONIC, &t0);
                t0d = t0.tv_sec + (double)t0.tv_nsec / 1000000000.0;

                fprintf(frec, "sample,time,");
                for(int i = 0; i <= PID_LAST; i++) {
                    fprintf(frec, "%s,", vars[i]->name);
                }
                for(int e = 0; e < nb_extra_var_ids; e++) {
                    fprintf(frec, "%s", vars[extra_var_ids[e]]->name);
                    if(e != nb_extra_var_ids - 1)
                        fprintf(frec, ",");
                    else
                        fprintf(frec, "\n");
                }

                sample = 0;
            }

            set_record(recording);
        }
        else if(record_enabled == 0 && recording == 1) {
            printf("STOP RECORD\n");
            recording = 0;
            set_record(recording);

            fclose(frec);
            chmod(filename, 0777);

            if(restart_rec == 1) record_enabled = 1;
            restart_rec = 0;
        }

        if(recording == 1) {
            struct timespec tnow;
            clock_gettime(CLOCK_MONOTONIC, &tnow);
            double timestamp = (tnow.tv_sec + (double)tnow.tv_nsec / 1000000000.0) - t0d;

            fprintf(frec, "%u,%.10g,", sample++, timestamp);
            for(int i = 0; i <= PID_LAST; i++) {
                fprintf(frec, "%.10g,", vars[i]->value);
            }
            for(int e = 0; e < nb_extra_var_ids; e++) {
                fprintf(frec, "%.10g", vars[extra_var_ids[e]]->value);
                if(e != nb_extra_var_ids - 1)
                    fprintf(frec, ",");
                else
                    fprintf(frec, "\n");
            }

            fflush(frec);
        }

        usleep(10000);
    }

    return NULL;
}

void start_thread_record(void)
{
    pthread_create(&record_thread, NULL, thread_record, NULL);
    pthread_detach(record_thread);
}