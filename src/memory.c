#include "memory.h"
#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/**
 * get_mem_info - Collect the seven memory and swap values from /proc/meminfo.
 * @mem: Destination structure owned by the caller.
 *
 * Values are converted from the kernel's kB units to MB. Returns 0 after all
 * seven fields are parsed, or -1 for invalid input, read, or parse failures.
 */
int get_mem_info(mem_info_t * mem) {
    // Error : Reject a null destination before storing parsed memory values.
    if(mem == NULL) {
        return -1;
    }

    FILE *fp;

    // /proc/meminfo provides kernel memory statistics as named text fields.
    fp = fopen("/proc/meminfo", "r");

    if(fp == NULL) {
        perror("file is not open");
        return -1;
    }

    char line[256];
    char* memory[7] = {"MemTotal", "MemFree", "MemAvailable", "Buffers", "Cached", "SwapTotal", "SwapFree"};

    int i = 0;

    // fgets() keeps parsing bounded to one line at a time.
    while(fgets(line, sizeof(line), fp) != NULL) {
        while(strncmp(line, memory[i], strlen(memory[i])) == 0) {
            char* parse = strchr(line, ':');
            char* end;

            // Error : Reject a matched field without its value separator.
            if(parse == NULL) {
                fclose(fp);
                return -1;
            }

            parse ++;

            while(isspace((unsigned char) *parse)) parse ++;

            // Error : Detect invalid or out-of-range numeric values before reporting success.
            errno = 0;

            if(i == 0) mem -> memTot = strtoull(parse, &end, 10) / 1024;
            if(i == 1) mem -> memFree = strtoull(parse, &end, 10) / 1024; 
            if(i == 2) mem -> memAvail = strtoull(parse, &end, 10) / 1024; 
            if(i == 3) mem -> buffer = strtoull(parse, &end, 10) / 1024; 
            if(i == 4) mem -> cached = strtoull(parse, &end, 10) / 1024; 
            if(i == 5) mem -> swapTot = strtoull(parse, &end, 10) / 1024; 
            if(i == 6) mem -> swapFree = strtoull(parse, &end, 10) / 1024; 

            if(end == parse || errno == ERANGE) {
                fclose(fp);
                return -1;
            }
            
            i ++;

            if(i == 7) {
                // Error : Close /proc/meminfo before returning after all expected fields.
                fclose(fp);
                return 0;
            }
        }
    }

    // Error : Do not report success when EOF or a read error leaves fields missing.
    int read_error = ferror(fp);
    fclose(fp);
    return read_error || i != 7 ? -1 : 0;
}

/**
 * displayInfoMemory - Print the values stored in a memory information record.
 * @mem: Memory record supplied by the caller; this function does not own it.
 */
void displayInfoMemory(mem_info_t * mem) {
    printf("Memory Total : %llu\n", mem -> memTot);
    printf("Memory Free : %llu\n", mem -> memFree);
    printf("Memory Available : %llu\n", mem -> memAvail);
    printf("Buffer : %llu\n", mem -> buffer);
    printf("Cached : %llu\n", mem -> cached);
    printf("Swap Total : %llu\n", mem -> swapTot);
    // Error : Label the free swap value accurately instead of repeating Swap Total.
    printf("Swap Free : %llu\n", mem -> swapFree);
    printf("\n==========================");
}
