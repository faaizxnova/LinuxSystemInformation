#include "cpu.h"
#include <ctype.h>
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/**
 * get_cpu_info - Read processor records from /proc/cpuinfo into a dynamic array.
 * @cpu: Receives the allocated array of processor records.
 * @count: Receives the number of complete records in the array.
 *
 * Each record owns its vendor and model strings. The caller owns the complete
 * result. On failure, outputs are reset and partial allocations are released.
 * Returns 0 when at least one complete record was read, or -1 on failure.
 */
int get_cpu_info(cpu_info_t **cpu, size_t *count) {
    // Error : Reject null output parameters before initializing or writing them.
    if(cpu == NULL || count == NULL) {
        return -1;
    }

    *cpu = NULL;
    *count = 0;

    FILE* fp;
    char line[256];
    char* info[4] = {"processor", "vendor_id", "model name", "cpu MHz"};
    int i = 0;
    
    // /proc/cpuinfo exposes processor records through the proc virtual filesystem.
    fp = fopen("/proc/cpuinfo", "r");

    if(fp == NULL) {
        perror("fopen\n");
        return -1;
    } 

    // Read each kernel field in its existing processor, vendor, model, clock order.
    while(fgets(line, sizeof(line), fp) != NULL) {
        while(strncmp(line, info[i], strlen(info[i])) == 0) {
                char* parse = strchr(line, ':');
                char* end;

                if(parse == NULL) {
                    // Error : Reject a matching field that lacks its value separator.
                    goto error;
                }

                parse ++;
                while(isspace((unsigned char)* parse)) parse ++;
                
                if(i == 0) {
                    // Grow the result once for each processor record in /proc/cpuinfo.
                    if(*count >= SIZE_MAX / sizeof(**cpu)) {
                        // Error : Prevent the result-array size calculation from overflowing.
                        goto error;
                    }

                    cpu_info_t *temp = realloc(
                        *cpu,
                        (*count + 1) * sizeof(**cpu)
                    );

                    if(temp == NULL) {
                        // Error : Do not lose the existing array or continue without a record.
                        goto error;
                    }

                    *cpu = temp;
                    (*cpu)[*count] = (cpu_info_t){0};
                    (*count)++;
                }

                size_t iter = *count - 1;

                if(i == 1) {
                    (*cpu)[iter].v_id = malloc(strlen(parse) + 1);

                    // Error : Stop before copying when allocation fails.
                    if((*cpu)[iter].v_id == NULL)
                        goto error;

                    // Error : Copy the terminating null byte so displayInfoCPU receives a valid string.
                    memcpy((*cpu)[iter].v_id, parse, strlen(parse) + 1);
                } if(i == 2) {
                    (*cpu)[iter].mname = malloc(strlen(parse) + 1);

                    // Error : Stop before copying when allocation fails and release the current vendor string.
                    if((*cpu)[iter].mname == NULL)
                        goto error;

                    // Error : Copy the terminating null byte so displayInfoCPU receives a valid string.
                    memcpy((*cpu)[iter].mname, parse, strlen(parse) + 1);
                } if(i == 3) {
                    errno = 0;
                    (*cpu)[iter].clock = strtod(parse, &end);

                    if(end == parse || errno == ERANGE) {
                        // Error : Reject an invalid or out-of-range CPU clock value.
                        goto error;
                    }

                    i = -1;
                } if(i == 0) {
                    (*cpu)[iter].logical_pross = atoi(parse);
                } 
                
            i ++;
            
        }
    }

    // Error : Reject read errors or a final processor record missing expected fields.
    int read_error = ferror(fp) || (*count > 0 && i != 0);
    fclose(fp);
    if(read_error || *count == 0)
        goto cleanup;

    return 0;

error:
    fclose(fp);
cleanup:
    for(size_t record = 0; record < *count; record++) {
        free((*cpu)[record].v_id);
        free((*cpu)[record].mname);
    }
    free(*cpu);
    *cpu = NULL;
    *count = 0;
    return -1;
}

/**
 * displayInfoCPU - Print records from a caller-owned dynamic CPU array.
 * @cpu: Array populated by get_cpu_info(); string pointers are borrowed here.
 * @count: Number of records in @cpu.
 */
void displayInfoCPU(const cpu_info_t *cpu, size_t count) {
    // Error : Avoid dereferencing a null array when a nonzero count is supplied.
    if(cpu == NULL && count != 0)
        return;

    for(size_t i = 0; i < count; ++ i) {
        // Error : Match the size_t loop counter with its printf conversion.
        printf("\n%zu\n", i + 1);
        printf("Processor : %d\n", cpu[i].logical_pross);
        printf("Vendor ID : %s", cpu[i].v_id);
        printf("Model name : %s", cpu[i].mname);
        printf("Clock : %.3f", cpu[i].clock);
        printf("\n==========================");
    }
}
