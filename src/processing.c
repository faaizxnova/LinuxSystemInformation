#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <errno.h>
#include <limits.h>
#include <stdint.h>
#include <sys/types.h>

#include "processing.h"

/**
 * get_system_uptime - Read uptime and idle seconds from /proc/uptime.
 * @uptime: Caller-owned destination for the two kernel values.
 *
 * Returns 0 after both values are parsed, or -1 on open or parse failure.
 */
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

/**
 * get_load_average - Read load averages and task counts from /proc/loadavg.
 * @load: Caller-owned destination for the parsed fields.
 *
 * Returns 0 after all six conversions succeed, or -1 on failure.
 */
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

/**
 * get_cpu_stats - Read aggregate CPU tick counters from the first /proc/stat line.
 * @stats: Caller-owned destination for the ten counters.
 *
 * Returns 0 after all counters are parsed, or -1 on failure.
 */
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

/**
 * get_process_list - Enumerate numeric process directories under /proc.
 * @processes: Receives an allocated array of PID-initialized records.
 * @count: Receives the number of records in the array.
 *
 * The caller owns the returned array. Returns -1 and clears outputs if the
 * directory cannot be read completely or allocation fails.
 */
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

    // Error : Distinguish a failed readdir() from a complete /proc scan.
    while (1)
    {
        errno = 0;
        entry = readdir(dir);

        if (entry == NULL)
        {
            if (errno != 0)
                goto cleanup;
            break;
        }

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

        (*processes)[*count] = (process_info_t) {
            .pid = (pid_t)pid
        };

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

/**
 * get_process_metadata - Read one process's status fields from /proc/PID/status.
 * @process: PID record whose metadata fields are replaced on success.
 *
 * The function owns process->name and replaces it while parsing. Returns 0
 * when required fields are present, or -1 on file, parse, or allocation error.
 */
int get_process_metadata(process_info_t *process)
{
    if (process == NULL || process->pid <= 0)
        return -1;

    char path[64];

    int len = snprintf(path, sizeof(path),
                       "/proc/%d/status", (int)process->pid);

    if (len < 0 || (size_t)len >= sizeof(path))
        return -1;

    FILE *fp = fopen(path, "r");

    if (fp == NULL)
        return -1;

    // Reset prior metadata so absent fields stay unavailable.
    free(process->name);
    process->name = NULL;

    process->ppid = 0;
    process->state = '\0';
    process->uid = 0;
    process->threads = 0;
    process->virtual_memory = 0;
    process->resident_memory = 0;

    char line[512];

    unsigned int found = 0;

    while (fgets(line, sizeof(line), fp) != NULL)
    {
        if (strncmp(line, "Name:", 5) == 0)
        {
            char *value = line + 5;

            while (*value == ' ' || *value == '\t')
                value++;

            value[strcspn(value, "\n")] = '\0';

            size_t length = strlen(value);

            process->name = malloc(length + 1);

            if (process->name == NULL)
                goto cleanup;

            memcpy(process->name, value, length + 1);
            found |= 1U;
        }

        else if (strncmp(line, "State:", 6) == 0)
        {
            if (sscanf(line + 6, " %c", &process->state) != 1)
                goto cleanup;

            found |= 2U;
        }

        else if (strncmp(line, "PPid:", 5) == 0)
        {
            int value;

            if (sscanf(line + 5, "%d", &value) != 1 || value < 0)
                goto cleanup;

            process->ppid = (pid_t)value;
            found |= 4U;
        }

        else if (strncmp(line, "Uid:", 4) == 0)
        {
            if (sscanf(line + 4, "%u", &process->uid) != 1)
                goto cleanup;

            found |= 8U;
        }

        else if (strncmp(line, "Threads:", 8) == 0)
        {
            if (sscanf(line + 8, "%u", &process->threads) != 1)
                goto cleanup;

            found |= 16U;
        }

        else if (strncmp(line, "VmSize:", 7) == 0)
        {
            unsigned long long kb;

            if (sscanf(line + 7, "%llu", &kb) != 1 ||
                kb > ULLONG_MAX / 1024ULL)
                goto cleanup;

            process->virtual_memory = kb * 1024ULL;
        }

        else if (strncmp(line, "VmRSS:", 6) == 0)
        {
            unsigned long long kb;

            if (sscanf(line + 6, "%llu", &kb) != 1 ||
                kb > ULLONG_MAX / 1024ULL)
                goto cleanup;

            process->resident_memory = kb * 1024ULL;
        }
    }

    // Error : Do not accept a truncated status file as complete after a read error.
    if (ferror(fp))
        goto cleanup;

    fclose(fp);

    // Name, State, PPid, Uid and Threads must all be present for success.
    if ((found ^ 31U) != 0U)
        goto failure;

    return 0;

cleanup:
    fclose(fp);

failure:
    free(process->name);
    process->name = NULL;

    return -1;
}

/**
 * get_top_memory_processes - Copy the highest-RSS records into a sorted array.
 * @processes: Source records; their name pointers remain owned by the source.
 * @count: Number of source records.
 * @top_processes: Receives an allocated shallow-copy array.
 * @limit: Maximum number of records to copy.
 *
 * The caller owns only the returned array, not the borrowed name strings.
 * Returns the number copied, or zero when no result can be produced.
 */
size_t get_top_memory_processes(
    process_info_t *processes,
    size_t count,
    process_info_t **top_processes,
    size_t limit)
{
    if (top_processes == NULL)
        return 0;

    *top_processes = NULL;

    if (processes == NULL || count == 0 || limit == 0)
        return 0;

    size_t result_count = count < limit ? count : limit;

    if (result_count > SIZE_MAX / sizeof(**top_processes))
        return 0;

    process_info_t *result = malloc(
        result_count * sizeof(*result)
    );

    if (result == NULL)
        return 0;

    size_t selected = 0;

    for (size_t i = 0; i < count; i++)
    {
        size_t position = selected;

        while (position > 0 &&
               processes[i].resident_memory >
               result[position - 1].resident_memory)
        {
            position--;
        }

        if (position >= result_count)
            continue;

        if (selected < result_count)
            selected++;

        for (size_t j = selected - 1; j > position; j--)
            result[j] = result[j - 1];

        result[position] = processes[i];
    }

    *top_processes = result;

    return selected;
}
