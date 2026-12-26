#ifndef PROCESSING_H
#define PROCESSING_H

#include <sys/types.h>

/** Process values read from one /proc/PID/status file. */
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

/** Read uptime and idle seconds from /proc/uptime. */
int get_system_uptime(system_uptime_t *uptime);

/** Read load averages and task counts from /proc/loadavg. */
int get_load_average(load_average_t *load);

/** Read aggregate CPU tick counters from /proc/stat. */
int get_cpu_stats(cpu_stats_t *stats);

/** Enumerate numeric process directories; caller owns the returned array. */
int get_process_list(process_info_t **processes, size_t *count);

/** Fill process fields from /proc/PID/status; the record owns its name string. */
int get_process_metadata(process_info_t *process);

/**
 * get_top_memory_processes - Allocate a descending-RSS shallow-copy array.
 * @processes: Source records; their name strings remain source-owned.
 * @count: Number of source records.
 * @top_processes: Receives the allocated copy array.
 * @limit: Maximum number of records to copy.
 * Returns the copied count, or zero when no result can be allocated.
 */
size_t get_top_memory_processes(
    process_info_t *processes,
    size_t count,
    process_info_t **top_processes,
    size_t limit
);

#endif
