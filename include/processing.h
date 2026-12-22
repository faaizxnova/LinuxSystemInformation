#ifndef PROCESSING_H
#define PROCESSING_H
#include <sys/types.h>

typedef struct
{
    pid_t pid;
    pid_t ppid;

    char *name;
    char state;

    unsigned int uid;
    unsigned int threads;

    unsigned long long virtual_memory;
    unsigned long long resident_memory;

} process_info_t;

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

typedef struct
{
    unsigned long long user;
    unsigned long long nice;
    unsigned long long system;
    unsigned long long idle;
    unsigned long long iowait;
    unsigned long long irq;
    unsigned long long softirq;
    unsigned long long steal;
    unsigned long long guest;
    unsigned long long guest_nice;

} cpu_stats_t;

int get_system_uptime(system_uptime_t *uptime);
int get_load_average(load_average_t *load);
int get_cpu_stats(cpu_stats_t *stats);
int get_process_list(process_info_t **processes, size_t *count);
int get_process_metadata(process_info_t *process);
size_t get_top_memory_processes(
    process_info_t *processes,
    size_t count,
    process_info_t **top_processes,
    size_t limit
);

#endif