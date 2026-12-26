#ifndef CPU_H
#define CPU_H

#include <stddef.h>

/** CPU fields collected from one processor entry in /proc/cpuinfo. */
typedef struct {
    double clock;
    char* v_id;
    char* mname;
    unsigned int logical_pross;
} cpu_info_t;

/**
 * get_cpu_info - Collect processor entries into a dynamically sized array.
 * @cpu: Receives the allocated array; caller owns it and its strings.
 * @count: Receives the number of complete processor records.
 * Returns 0 when records were collected, or -1 on input, read, or allocation error.
 */
// Error : Return a dynamically sized record array and its count instead of assuming eleven CPUs.
int get_cpu_info(cpu_info_t **cpu, size_t *count);

/** Print @count CPU records without taking ownership of their strings. */
void displayInfoCPU(const cpu_info_t *cpu, size_t count);

#endif
