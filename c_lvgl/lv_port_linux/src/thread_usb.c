
#define _DEFAULT_SOURCE /* needed for usleep() */

#include <pthread.h>
#include "thread_affinity.h"

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <assert.h>
#include <string.h>
#include <errno.h>
#include <mntent.h>
#include <time.h>

#include "thread_usb.h"
#include "thread_record.h"
#include "vars.h"

pthread_t th_usb;


extern int write_usb_enable;

static char usb_mount_point[256] = "/data";
static pthread_mutex_t usb_mount_mutex = PTHREAD_MUTEX_INITIALIZER;

void usb_get_mount_point(char * out, size_t out_size)
{
    pthread_mutex_lock(&usb_mount_mutex);
    strncpy(out, usb_mount_point, out_size - 1);
    out[out_size - 1] = '\0';
    pthread_mutex_unlock(&usb_mount_mutex);
}

/* Prefer the real device mount; systemd automounts appear first as systemd-1 autofs mounts. */
static int find_usb_mount(char * out, size_t out_size)
{
    FILE *mtab = setmntent("/proc/mounts", "r");
    struct mntent *mnt;
    char autofs_mount[256] = "";

    if (mtab == NULL) {
        return 0; // Erreur d'ouverture
    }

    while ((mnt = getmntent(mtab)) != NULL) {
        if (strncmp(mnt->mnt_fsname, "/dev/sd", 7) == 0) {
            strncpy(out, mnt->mnt_dir, out_size - 1);
            out[out_size - 1] = '\0';
            endmntent(mtab);
            return 1;
        }
        if (strcmp(mnt->mnt_fsname, "systemd-1") == 0 && strcmp(mnt->mnt_type, "autofs") == 0 &&
            strncmp(mnt->mnt_dir, "/media/usb-", 11) == 0 && autofs_mount[0] == '\0') {
            strncpy(autofs_mount, mnt->mnt_dir, sizeof(autofs_mount) - 1);
            autofs_mount[sizeof(autofs_mount) - 1] = '\0';
        }
    }

    endmntent(mtab);
    if (autofs_mount[0] != '\0') {
        strncpy(out, autofs_mount, out_size - 1);
        out[out_size - 1] = '\0';
        return 1;
    }
    return 0;
}

/* Dumps every current mount entry to diagnose missing device and automount entries. */
static void debug_dump_mounts(void)
{
    FILE *mtab = setmntent("/proc/mounts", "r");
    struct mntent *mnt;

    if(mtab == NULL) {
        fprintf(stderr, "[USB] debug: failed to open /proc/mounts: %s\n", strerror(errno));
        return;
    }
    fprintf(stderr, "[USB] debug: no /dev/sd* or /media/usb-* systemd autofs mount found, current /proc/mounts:\n");
    while((mnt = getmntent(mtab)) != NULL) {
        fprintf(stderr, "[USB] debug:   %s -> %s (%s)\n", mnt->mnt_fsname, mnt->mnt_dir, mnt->mnt_type);
    }
    endmntent(mtab);
}

static void * thread_usb(void *arg)
{
    set_current_thread_affinity(1);


    printf("Entering %s\n",__FUNCTION__ );

    time_t last_debug_dump = 0;

    while(1)
    {

        char mount_point[256] = "";
        int found = find_usb_mount(mount_point, sizeof(mount_point));
        char probe_path[sizeof(mount_point) + 2];
        /* Trailing "/." forces the kernel to trigger the autofs automount before the permission check. */
        snprintf(probe_path, sizeof(probe_path), "%s/.", mount_point);
        int access_result = found ? access(probe_path, F_OK | W_OK) : -1;
        int access_errno = access_result < 0 ? errno : 0;
        int mounted = found && access_result == 0;

        if(acquisition_debug_is_enabled() && !mounted && time(NULL) - last_debug_dump >= 2) {
            if(found) fprintf(stderr, "[USB] debug: found mount target %s but access() failed: %s\n", mount_point, strerror(access_errno));
            else debug_dump_mounts();
            last_debug_dump = time(NULL);
        }

        if(mounted)
        {
            pthread_mutex_lock(&usb_mount_mutex);
            strncpy(usb_mount_point, mount_point, sizeof(usb_mount_point) - 1);
            usb_mount_point[sizeof(usb_mount_point) - 1] = '\0';
            pthread_mutex_unlock(&usb_mount_mutex);

            if(write_usb_enable==0)
            {
                fprintf(stderr,"USB storage is available on %s\n", mount_point);
                write_usb_enable=1;
                restart_record();
            }


        }
        else
        {

            if(write_usb_enable==1)
            {
                fprintf(stderr,"WARNING, USB storage not available\n");
                write_usb_enable=0;
                restart_record();
            }

        }





        usleep(200000);
    }


    return NULL;
}

void start_thread_usb()
{

	pthread_create(&th_usb, NULL, (void *)thread_usb, NULL);
    pthread_detach(th_usb);
}