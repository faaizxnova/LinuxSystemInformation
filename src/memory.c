#include "memory.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int get_mem_info(mem_info_t * mem) {
    FILE *fp;

    fp = fopen("/proc/meminfo", "r");

    if(fp == NULL) {
        perror("file is not open");
        return -1;
    }

    char line[256];
    char* memory[7] = {"MemTotal", "MemFree", "MemAvailable", "Buffers", "Cached", "SwapTotal", "SwapFree"};

    int i = 0;

    while(fgets(line, sizeof(line), fp) != NULL) {
        while(strncmp(line, memory[i], strlen(memory[i])) == 0) {
            char* parse = strchr(line, ':');
            char* end;

            parse ++;

            while(isspace((unsigned char) *parse)) parse ++;

            if(i == 0) mem -> memTot = strtoull(parse, &end, 10) / 1024;
            if(i == 1) mem -> memFree = strtoull(parse, &end, 10) / 1024; 
            if(i == 2) mem -> memAvail = strtoull(parse, &end, 10) / 1024; 
            if(i == 3) mem -> buffer = strtoull(parse, &end, 10) / 1024; 
            if(i == 4) mem -> cached = strtoull(parse, &end, 10) / 1024; 
            if(i == 5) mem -> swapTot = strtoull(parse, &end, 10) / 1024; 
            if(i == 6) mem -> swapFree = strtoull(parse, &end, 10) / 1024; 
            
            i ++;

            if(i == 7) return 0;
        }
    }

    return 0;
}

void displayInfoMemory(mem_info_t * mem) {
    printf("Memory Total : %llu\n", mem -> memTot);
    printf("Memory Free : %llu\n", mem -> memFree);
    printf("Memory Available : %llu\n", mem -> memAvail);
    printf("Buffer : %llu\n", mem -> buffer);
    printf("Cached : %llu\n", mem -> cached);
    printf("Swap Total : %llu\n", mem -> swapTot);
    printf("Swap Total : %llu\n", mem -> swapFree);
    printf("\n==========================");
}
