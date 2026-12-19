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