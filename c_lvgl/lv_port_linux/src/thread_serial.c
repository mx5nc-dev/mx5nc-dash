#define _GNU_SOURCE
#include <pthread.h>
#include "thread_affinity.h"

#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <unistd.h>
#include <assert.h>
#include <time.h>
#include <string.h>

#include <fcntl.h>
#include <termios.h>
#include <errno.h>
#include <sys/ioctl.h>

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <termios.h>
#include <unistd.h>
#include <time.h>
#include <sys/ioctl.h>
#include <sys/stat.h>
#include <signal.h>

#include "thread_serial.h"
#include "vars.h"

pthread_t th_serial;

int file_handle;

static char serial_history[SERIAL_HISTORY_SIZE][SERIAL_MESSAGE_MAX_LEN];
static int serial_history_count = 0;
static pthread_mutex_t serial_history_mutex = PTHREAD_MUTEX_INITIALIZER;

static void push_serial_history(const char * message)
{
    pthread_mutex_lock(&serial_history_mutex);
    for(int i = SERIAL_HISTORY_SIZE - 1; i > 0; i--) {
        strncpy(serial_history[i], serial_history[i - 1], SERIAL_MESSAGE_MAX_LEN - 1);
        serial_history[i][SERIAL_MESSAGE_MAX_LEN - 1] = '\0';
    }
    strncpy(serial_history[0], message, SERIAL_MESSAGE_MAX_LEN - 1);
    serial_history[0][SERIAL_MESSAGE_MAX_LEN - 1] = '\0';
    if(serial_history_count < SERIAL_HISTORY_SIZE) serial_history_count++;
    pthread_mutex_unlock(&serial_history_mutex);
}

void serial_get_history(serial_history_t * history)
{
    pthread_mutex_lock(&serial_history_mutex);
    memcpy(history->messages, serial_history, sizeof(serial_history));
    history->count = serial_history_count;
    pthread_mutex_unlock(&serial_history_mutex);
}


int set_interface_attribs(int fd, int speed)
{
    struct termios tty;

    if (tcgetattr(fd, &tty) < 0) {
        printf("Error from tcgetattr: %s\n", strerror(errno));
        return -1;
    }

    cfsetospeed(&tty, (speed_t)speed);
    cfsetispeed(&tty, (speed_t)speed);

    tty.c_cflag |= (CLOCAL | CREAD);    /* ignore modem controls */
    tty.c_cflag &= ~CSIZE;
    tty.c_cflag |= CS8;         /* 8-bit characters */
    tty.c_cflag &= ~PARENB;     /* no parity bit */
    tty.c_cflag &= ~CSTOPB;     /* only need 1 stop bit */
    tty.c_cflag &= ~CRTSCTS;    /* no hardware flowcontrol */

    /* setup for non-canonical mode */
    tty.c_iflag &= ~(IGNBRK | BRKINT | PARMRK | ISTRIP | INLCR | IGNCR | ICRNL | IXON);
    tty.c_lflag &= ~(ECHO | ECHONL | ICANON | ISIG | IEXTEN);
    tty.c_oflag &= ~OPOST;

    /* fetch bytes as they become available */
    tty.c_cc[VMIN] = 1;
    tty.c_cc[VTIME] = 1;

    if (tcsetattr(fd, TCSANOW, &tty) != 0) {
        printf("Error from tcsetattr: %s\n", strerror(errno));
        return -1;
    }
    return 0;
}



static void process_serial(char * buf, int rd_len)
{
    (void)rd_len;
    char * saveptr;
    char * token = strtok_r(buf, ",#", &saveptr);

    while(token != NULL) {
        char * separator = strchr(token, '=');
        if(separator != NULL) {
            *separator = '\0';
            const char * value_text = separator + 1;
            int variable_id = -1;

            if(strcmp(token, "Lambda") == 0) variable_id = SPARTAN_LAMBDA_A;
            else if(strcmp(token, "Heater") == 0) variable_id = SPARTAN_HEATER_A;
            else if(strcmp(token, "OILT") == 0) variable_id = OILT;
            else if(strcmp(token, "OILP") == 0) variable_id = OILP;

            if(variable_id >= 0) {
                char * end;
                errno = 0;
                double value = strtod(value_text, &end);
                if(end != value_text && *end == '\0' && errno != ERANGE && isfinite(value)) {
                    vars[variable_id]->simulation_enabled = false;
                    vars[variable_id]->value = value;
                    refresh_pid(vars[variable_id]);
                    acquisition_debug_log("SERIAL", vars[variable_id]);
                }
            }
        }
        token = strtok_r(NULL, ",#", &saveptr);
    }
}

static void * thread_serial(void *arg)
{
    set_current_thread_affinity(1);
    _vars *v;

    printf("Entering %s\n",__FUNCTION__ );



    char buffer[2048];
    char str[4096];
    char * portname="/dev/ttyPI";

    int fd;
    int in_bytes;
    int rd_len;
    char found_end=0;
    char found_start=0;


    fd = open(portname, O_RDWR | O_NOCTTY | O_SYNC);
    if (fd < 0) {
        printf("Error opening %s: %s\n", portname, strerror(errno));
        return NULL;
    }

    mode_t mode = S_IRUSR | S_IWUSR | S_IRGRP | S_IROTH;


    /*baudrate 115200, 8 bits, no parity, 1 stop bit */
    set_interface_attribs(fd, B115200);


    read(fd, buffer, sizeof(buffer) - 1); // read buffer to flush
    memset(str,0,4096);
    memset(buffer,0,2048);
    int offset=0;



    while(1)
    {

 // do we have any byte in buffer
 ioctl(fd,FIONREAD,&in_bytes);

 int i;
 char delim_found=0;
 if(in_bytes > 0)
 {
   // yes then read the input

   memset(buffer,0,2048);
   int in_read=0;
   rd_len = read(fd, buffer, sizeof(buffer) - 1);
   if (rd_len > 0) {
        in_read=0;

       // printf("LEN=%d %d [%s]\n",rd_len,strlen(buffer),buffer);
        delim_found=0;
        for(int i=0;i<rd_len;i++)
        {
            if (buffer[i]=='S')
            {
                offset=rd_len-i;
                memcpy(str,buffer+i,offset);

              //  printf("Start found @%d len=%d\n", i, offset);
                found_start=1;
                in_read=1;
                delim_found=1;
            }
            else if (buffer[i]=='#')
            {
               // printf("END found @%d in_read=%d\n", i,in_read);
                if(in_read==1)
                {
                    offset=0;
                    memset(str,0,2048);
                }
                memcpy(str+offset,buffer,i);
                found_end=1;
                delim_found=1;

            }
        }
        if(delim_found==0&&found_start==1&&found_end==0)
         {   memcpy(str+offset,buffer,rd_len);
            offset+=rd_len;
           // printf("rd_len=%d offset=%d\n",rd_len,offset);
         }

        if(found_end)
        {
            push_serial_history(str);
            process_serial(str, strlen(str));
            memset(str,0,4096);
            memset(buffer,0,2048);
            found_end=0;
            found_start=0;
            found_start=0;
            offset=0;
            delim_found=0;
        }

   }
   else if (rd_len < 0) {
     printf("Error from read: %d: %s\n", rd_len, strerror(errno));
   }
   else {  /* rd_len == 0 */
     printf("Timeout from read\n");
   }
 }
 else
  usleep(10000);
    }


    return NULL;
}



void start_thread_serial()
{

	pthread_create(&th_serial, NULL, (void *)thread_serial, NULL);
    pthread_detach(th_serial);
}


////////////
