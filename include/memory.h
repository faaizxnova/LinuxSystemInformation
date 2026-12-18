#ifndef MEMORY_H
#define MEMORY_H

typedef struct {
    unsigned long long memTot;
    unsigned long long memFree;
    unsigned long long memAvail;
    unsigned long long buffer;
    unsigned long long cached;
    unsigned long long swapTot;
    unsigned long long swapFree;
} mem_info_t;

int get_mem_info(mem_info_t *mem);
void displayInfoMemory(mem_info_t *mem);

#endif
