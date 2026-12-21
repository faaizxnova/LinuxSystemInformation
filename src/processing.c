#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <errno.h>
#include <limits.h>
#include <stdint.h>
#include <sys/types.h>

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

int get_cpu_stats(cpu_stats_t *stats)
{
    if (stats == NULL)
        return -1;

    FILE *fp = fopen("/proc/stat", "r");

    if (fp == NULL)
        return -1;

    int result = fscanf(fp,
                        "cpu %llu %llu %llu %llu %llu %llu %llu %llu %llu %llu",
                        &stats->user,
                        &stats->nice,
                        &stats->system,
                        &stats->idle,
                        &stats->iowait,
                        &stats->irq,
                        &stats->softirq,
                        &stats->steal,
                        &stats->guest,
                        &stats->guest_nice);

    fclose(fp);

    if (result != 10)
        return -1;

    return 0;
}

int get_process_list(process_info_t **processes, size_t *count)
{
    if (processes == NULL || count == NULL)
        return -1;

    *processes = NULL;
    *count = 0;

    DIR *dir = opendir("/proc");

    if (dir == NULL)
        return -1;

    struct dirent *entry;
    size_t capacity = 0;

    while ((entry = readdir(dir)) != NULL)
    {
        char *endptr;

        errno = 0;
        long pid = strtol(entry->d_name, &endptr, 10);

        if (errno != 0 || endptr == entry->d_name ||
            *endptr != '\0' || pid <= 0 || pid > INT_MAX)
            continue;

        if (*count == capacity)
        {
            size_t new_capacity = capacity == 0 ? 16 : capacity * 2;

            if (new_capacity < capacity ||
                new_capacity > SIZE_MAX / sizeof(**processes))
                goto cleanup;

            process_info_t *temp = realloc(
                *processes,
                new_capacity * sizeof(**processes)
            );

            if (temp == NULL)
                goto cleanup;

            *processes = temp;
            capacity = new_capacity;
        }

        (*processes)[*count].pid = (pid_t)pid;
        (*count)++;
    }

    if (closedir(dir) == -1)
        goto failure;

    return 0;

cleanup:
    closedir(dir);

failure:
    free(*processes);
    *processes = NULL;
    *count = 0;

    return -1;
}

