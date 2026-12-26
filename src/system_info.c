
#include <stdlib.h>
#include <string.h>

#include "system_info.h"

/**
 * collect_system_info - Collect all modules into one caller-owned snapshot.
 * @info: Zero-initialized destination or a result already released by this API.
 *
 * Each module's status is stored separately. Returns -1 only for a null
 * destination; otherwise all modules are attempted and this function returns 0.
 */
int collect_system_info(system_info_t *info)
{
    if (info == NULL)
        return -1;

    /*
     * The caller must pass a zero-initialized structure,
     * or release its previous contents before collecting again.
     */
    *info = (system_info_t){0};

    // CPU Information
    // Error : Let the CPU collector allocate records for the processor count it discovers.
    info->cpu_status = get_cpu_info(&info->cpu, &info->cpu_count);

    // Memory Information
    info->memory_status = get_mem_info(&info->memory);

    // Storage Information
    info->storage_status = get_storage_info(&info->storage);

    // Partition Information
    info->partition_status = get_partition_info(
        &info->partitions,
        &info->partition_count
    );

    // Filesystem Information
    info->filesystem_status = get_mount_info(
        &info->mounts,
        &info->mount_count
    );

    // System Uptime
    info->uptime_status = get_system_uptime(&info->uptime);

    // Load Average
    info->load_average_status = get_load_average(
        &info->load_average
    );

    // CPU Runtime Statistics
    info->cpu_stats_status = get_cpu_stats(&info->cpu_stats);

    // Process Information
    info->process_status = get_process_list(
        &info->processes,
        &info->process_count
    );

    if (info->process_status == 0)
    {
        for (size_t i = 0; i < info->process_count; i++)
        {
            if (get_process_metadata(&info->processes[i]) != 0)
            {
                free(info->processes[i].name);
                info->processes[i].name = NULL;
            }
        }

        info->top_process_count = get_top_memory_processes(
            info->processes,
            info->process_count,
            &info->top_processes,
            SYSTEM_TOP_PROCESS_COUNT
        );
    }

    // Firmware Information
    info->firmware_status = get_firmware_info(&info->firmware);

    return 0;
}

/**
 * free_system_info - Release all allocations owned by a system snapshot.
 * @info: Snapshot to clear; NULL is accepted.
 *
 * Top-process entries borrow names from the process array, so only their copied
 * array is freed separately. The structure is zeroed after all owned data.
 */
void free_system_info(system_info_t *info)
{
    if (info == NULL)
        return;

    // CPU strings
    // Error : Free only the dynamically discovered CPU records.
    for (size_t i = 0; i < info->cpu_count; i++)
    {
        free(info->cpu[i].v_id);
        free(info->cpu[i].mname);
    }
    free(info->cpu);

    // Storage model
    free(info->storage.model);

    // Partition strings, mount-index arrays, and result array
    for (size_t i = 0; i < info->partition_count; i++)
    {
        free(info->partitions[i].name);
        free(info->partitions[i].parent_device);
        free(info->partitions[i].mount_indices);
    }

    free(info->partitions);

    // Mount strings and result array
    for (size_t i = 0; i < info->mount_count; i++)
    {
        free(info->mounts[i].source);
        free(info->mounts[i].mount_point);
        free(info->mounts[i].filesystem_type);
    }

    free(info->mounts);

    // Top-process records borrow names from the process array.
    free(info->top_processes);

    for (size_t i = 0; i < info->process_count; i++)
    {
        free(info->processes[i].name);
    }

    free(info->processes);

    // Firmware strings
    free_firmware_info(&info->firmware);

    // Reset pointers, counts, values, and statuses after release.
    memset(info, 0, sizeof(*info));
}
