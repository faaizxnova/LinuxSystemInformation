#include <stdio.h>
#include "processing.h"

int get_system_uptime(system_uptime_t *uptime)
{
    if (uptime == NULL)
        return -1;

    FILE *fp = fopen("/proc/uptime", "r");

    if (fp == NULL)
        return -1;

    int result = fscanf(fp, "%lf %lf",
                        &uptime->uptime_seconds,
                        &uptime->idle_seconds);

    fclose(fp);

    if (result != 2)
        return -1;

    return 0;
}

int get_load_average(load_average_t *load)
{
    if (load == NULL)
        return -1;

    FILE *fp = fopen("/proc/loadavg", "r");

    if (fp == NULL)
        return -1;

    int result = fscanf(fp,
                        "%lf %lf %lf %u/%u %u",
                        &load->load_1min,
                        &load->load_5min,
                        &load->load_15min,
                        &load->runnable_processes,
                        &load->total_processes,
                        &load->last_pid);

    fclose(fp);

    if (result != 6)
        return -1;

    return 0;
}