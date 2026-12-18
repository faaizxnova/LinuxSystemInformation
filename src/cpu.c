#include "cpu.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int get_cpu_info(cpu_info_t * cpu) {
    FILE* fp;
    char line[256];
    char* info[4] = {"processor", "vendor_id", "model name", "cpu MHz"};
    int iter = 0;
    int i = 0;
    
    fp = fopen("/proc/cpuinfo", "r");

    if(fp == NULL) {
        perror("fopen\n");
        return -1;
    } 

    while(fgets(line, sizeof(line), fp) != NULL) {
        while(strncmp(line, info[i], strlen(info[i])) == 0) {
                char* parse = strchr(line, ':');
                char* end;
                parse ++;
                while(isspace((unsigned char)* parse)) parse ++;
                
                if(i == 1) {
                    cpu[iter].v_id = malloc(strlen(parse) + 1);
                    strncpy(cpu[iter].v_id, parse, strlen(parse));
                } if(i == 2) {
                    cpu[iter].mname = malloc(strlen(parse) + 1);
                    strncpy(cpu[iter].mname, parse, strlen(parse));
                } if(i == 3) {
                    cpu[iter].clock = strtod(parse, &end);
                    iter ++;
                    i = -1;
                } if(i == 0) {
                    cpu[iter].logical_pross = atoi(parse);
                } 
                
            i ++;
            
            if(iter == 11) return 0;
        }
    }

    return 0;
}

void displayInfoCPU(cpu_info_t * cpu) {
    for(int i = 0; i < 11; ++ i) {
        printf("\n%d\n", i + 1);
        printf("Processor : %d\n", cpu[i].logical_pross);
        printf("Vendor ID : %s", cpu[i].v_id);
        printf("Model name : %s", cpu[i].mname);
        printf("Clock : %.3f", cpu[i].clock);
        printf("\n==========================");
    }
}
