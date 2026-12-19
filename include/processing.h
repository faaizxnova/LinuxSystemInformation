#ifndef PROCESSING_H
#define PROCESSING_H

typedef struct
{
    double uptime_seconds;
    double idle_seconds;

} system_uptime_t;

typedef struct
{
    double load_1min;
    double load_5min;
    double load_15min;

    unsigned int runnable_processes;
    unsigned int total_processes;

    unsigned int last_pid;

} load_average_t;

int get_system_uptime(system_uptime_t *uptime);
int get_load_average(load_average_t *load);

#endif