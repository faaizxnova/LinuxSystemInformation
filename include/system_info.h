
#ifndef SYSTEM_INFO_H
#define SYSTEM_INFO_H

#include <stddef.h>

#include "cpu.h"
#include "memory.h"
#include "storage.h"
#include "block_device.h"
#include "partition.h"
#include "filesystem.h"
#include "processing.h"
#include "firmware.h"

#define SYSTEM_CPU_COUNT 11
#define SYSTEM_TOP_PROCESS_COUNT 5

typedef struct
{
    /* CPU */
    cpu_info_t cpu[SYSTEM_CPU_COUNT];
    int cpu_status;

    /* Memory */
    mem_info_t memory;
    int memory_status;

    /* Storage */
    storage_info_t storage;
    int storage_status;

    /* Partitions */
    partition_info_t *partitions;
    size_t partition_count;
    int partition_status;

    /* Filesystems */
    mount_info_t *mounts;
    size_t mount_count;
    int filesystem_status;

    /* Processing */
    system_uptime_t uptime;
    load_average_t load_average;
    cpu_stats_t cpu_stats;

    int uptime_status;
    int load_average_status;
    int cpu_stats_status;

    /* Processes */
    process_info_t *processes;
    size_t process_count;

    process_info_t *top_processes;
    size_t top_process_count;

    int process_status;

    /* Firmware */
    firmware_info_t firmware;
    int firmware_status;

} system_info_t;

int collect_system_info(system_info_t *info);

void free_system_info(system_info_t *info);

#endif
