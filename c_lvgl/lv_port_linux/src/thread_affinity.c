#define _GNU_SOURCE
#include "thread_affinity.h"

#include <errno.h>
#include <pthread.h>
#include <sched.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

int set_current_thread_affinity(int cpu)
{
    long cpu_count = sysconf(_SC_NPROCESSORS_ONLN);
    if(cpu_count <= cpu) {
        fprintf(stderr, "CPU %d unavailable, using the default thread affinity\n", cpu);
        return -1;
    }

    cpu_set_t cpuset;
    CPU_ZERO(&cpuset);
    CPU_SET(cpu, &cpuset);
    int result = pthread_setaffinity_np(pthread_self(), sizeof(cpuset), &cpuset);
    if(result != 0) {
        fprintf(stderr, "Unable to pin thread to CPU %d: %s\n", cpu, strerror(result));
        return -1;
    }
    return 0;
}
