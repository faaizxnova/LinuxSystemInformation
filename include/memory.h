#ifndef MEMORY_H
#define MEMORY_H

/** Memory and swap values parsed from /proc/meminfo, stored in MB. */
typedef struct {
    unsigned long long memTot;
    unsigned long long memFree;
    unsigned long long memAvail;
    unsigned long long buffer;
    unsigned long long cached;
    unsigned long long swapTot;
    unsigned long long swapFree;
} mem_info_t;

/**
 * get_mem_info - Read the seven memory and swap fields from /proc/meminfo.
 * @mem: Receives the parsed values in MB.
 * Returns 0 when all fields are read, or -1 on invalid input or read failure.
 */
int get_mem_info(mem_info_t *mem);

/** Print a memory record without taking ownership of it. */
void displayInfoMemory(mem_info_t *mem);

#endif
