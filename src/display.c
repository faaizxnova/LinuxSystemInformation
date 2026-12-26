
#include <stdio.h>

#include "display.h"

#define LINE "============================================================"

/** Print CPU records or the module's unavailable status. */
static void display_cpu(const system_info_t *info)
{
    printf("\n%s\n", LINE);
    printf("                    CPU INFORMATION\n");
    printf("%s\n", LINE);

    if (info->cpu_status != 0)
    {
        printf("CPU information unavailable.\n");
        return;
    }

    // Error : Display the discovered CPU count rather than a hard-coded total.
    for (size_t i = 0; i < info->cpu_count; i++)
    {
        printf("\nProcessor %zu\n", i + 1);
        printf("Processor ID : %u\n", info->cpu[i].logical_pross);
        printf("Vendor ID    : %s\n",
               info->cpu[i].v_id ? info->cpu[i].v_id : "Unavailable");
        printf("Model        : %s\n",
               info->cpu[i].mname ? info->cpu[i].mname : "Unavailable");
        printf("Clock        : %.2f MHz\n", info->cpu[i].clock);
    }
}

/** Print memory and swap values or the module's unavailable status. */
static void display_memory(const system_info_t *info)
{
    printf("\n%s\n", LINE);
    printf("                   MEMORY INFORMATION\n");
    printf("%s\n", LINE);

    if (info->memory_status != 0)
    {
        printf("Memory information unavailable.\n");
        return;
    }

    printf("Total Memory     : %llu MB\n", info->memory.memTot);
    printf("Free Memory      : %llu MB\n", info->memory.memFree);
    printf("Available Memory : %llu MB\n", info->memory.memAvail);
    printf("Buffers          : %llu MB\n", info->memory.buffer);
    printf("Cached           : %llu MB\n", info->memory.cached);

    printf("Swap Total       : %llu MB\n", info->memory.swapTot);
    printf("Swap Free        : %llu MB\n", info->memory.swapFree);
}

/** Print storage capacity, usage, and block-size values. */
static void display_storage(const system_info_t *info)
{
    printf("\n%s\n", LINE);
    printf("                   STORAGE INFORMATION\n");
    printf("%s\n", LINE);

    if (info->storage_status != 0)
    {
        printf("Storage information unavailable.\n");
        return;
    }

    printf("Model             : %s\n",
           info->storage.model ? info->storage.model : "Unavailable");

    printf("Total             : %.2f GiB\n", info->storage.totalGiB);
    printf("Free              : %.2f GiB\n", info->storage.freeGiB);
    printf("Available         : %.2f GiB\n", info->storage.availableGiB);
    printf("Used              : %.2f GiB\n", info->storage.usedGiB);
    printf("Usage             : %.2f%%\n", info->storage.usage);
    printf("Device Capacity   : %.2f GiB\n", info->storage.capacity);

    printf("Sector Count      : %llu\n", info->storage.secCount);
    printf("Logical Block     : %u bytes\n",
           info->storage.logical_block_size);
    printf("Physical Block    : %u bytes\n",
           info->storage.physical_block_size);
}

/** Print discovered partition metadata from the aggregate. */
static void display_partitions(const system_info_t *info)
{
    printf("\n%s\n", LINE);
    printf("                  PARTITION INFORMATION\n");
    printf("%s\n", LINE);

    if (info->partition_status != 0)
    {
        printf("Partition information unavailable.\n");
        return;
    }

    printf("Total Partitions: %zu\n", info->partition_count);

    for (size_t i = 0; i < info->partition_count; i++)
    {
        const partition_info_t *p = &info->partitions[i];

        printf("\nPartition %zu\n", i + 1);
        printf("Name             : %s\n",
               p->name ? p->name : "Unavailable");
        printf("Parent Device    : %s\n",
               p->parent_device ? p->parent_device : "Unavailable");
        printf("Partition Number : %u\n", p->partition_number);
        printf("Start Sector     : %llu\n", p->start_sector);
        printf("Sector Count     : %llu\n", p->sector_count);
        printf("Capacity         : %.2f GiB\n", p->capacityGiB);
        printf("Mount Count      : %zu\n", p->mount_count);
    }
}

/** Print mount records and statistics when available. */
static void display_filesystems(const system_info_t *info)
{
    printf("\n%s\n", LINE);
    printf("                 FILESYSTEM INFORMATION\n");
    printf("%s\n", LINE);

    if (info->filesystem_status != 0)
    {
        printf("Filesystem information unavailable.\n");
        return;
    }

    printf("Total Mount Points: %zu\n", info->mount_count);

    for (size_t i = 0; i < info->mount_count; i++)
    {
        const mount_info_t *m = &info->mounts[i];

        printf("\nMount %zu\n", i + 1);

        printf("Source       : %s\n",
               m->source ? m->source : "Unavailable");

        printf("Mount Point  : %s\n",
               m->mount_point ? m->mount_point : "Unavailable");

        printf("Filesystem   : %s\n",
               m->filesystem_type ? m->filesystem_type : "Unavailable");

        if (m->stats_available)
        {
            printf("Total        : %.2f GiB\n",
                   (double)m->totalBytes / (1024.0 * 1024.0 * 1024.0));

            printf("Free         : %.2f GiB\n",
                   (double)m->freeBytes / (1024.0 * 1024.0 * 1024.0));

            printf("Available    : %.2f GiB\n",
                   (double)m->availableBytes / (1024.0 * 1024.0 * 1024.0));

            printf("Used         : %.2f GiB\n",
                   (double)m->usedBytes / (1024.0 * 1024.0 * 1024.0));

            printf("Usage        : %.2f%%\n", m->usage);
        }
        else
        {
            printf("Filesystem statistics unavailable.\n");
        }
    }
}

/** Print uptime, load, CPU ticks, and the top memory processes. */
static void display_processing(const system_info_t *info)
{
    printf("\n%s\n", LINE);
    printf("                PROCESSING INFORMATION\n");
    printf("%s\n", LINE);

    // Uptime

    if (info->uptime_status == 0)
    {
        unsigned long long seconds =
            (unsigned long long)info->uptime.uptime_seconds;

        unsigned long long days = seconds / 86400;
        unsigned long long hours = (seconds % 86400) / 3600;
        unsigned long long minutes = (seconds % 3600) / 60;
        unsigned long long remaining = seconds % 60;

        printf("\nSystem Uptime\n");
        printf("Days    : %llu\n", days);
        printf("Hours   : %llu\n", hours);
        printf("Minutes : %llu\n", minutes);
        printf("Seconds : %llu\n", remaining);
    }
    else
    {
        printf("\nSystem uptime unavailable.\n");
    }

    // Load Average

    if (info->load_average_status == 0)
    {
        printf("\nLoad Average\n");
        printf("1 Minute  : %.2f\n",
               info->load_average.load_1min);
        printf("5 Minutes : %.2f\n",
               info->load_average.load_5min);
        printf("15 Minutes: %.2f\n",
               info->load_average.load_15min);

        printf("Runnable Processes : %u\n",
               info->load_average.runnable_processes);

        printf("Total Processes    : %u\n",
               info->load_average.total_processes);

        printf("Last PID           : %u\n",
               info->load_average.last_pid);
    }
    else
    {
        printf("\nLoad average unavailable.\n");
    }

    // CPU Runtime Statistics

    if (info->cpu_stats_status == 0)
    {
        const cpu_stats_t *c = &info->cpu_stats;

        printf("\nCPU Runtime Statistics (Raw Ticks)\n");
        printf("User       : %llu\n", c->user);
        printf("Nice       : %llu\n", c->nice);
        printf("System     : %llu\n", c->system);
        printf("Idle       : %llu\n", c->idle);
        printf("IO Wait    : %llu\n", c->iowait);
        printf("IRQ        : %llu\n", c->irq);
        printf("Soft IRQ   : %llu\n", c->softirq);
        printf("Steal      : %llu\n", c->steal);
        printf("Guest      : %llu\n", c->guest);
        printf("Guest Nice : %llu\n", c->guest_nice);
    }
    else
    {
        printf("\nCPU runtime statistics unavailable.\n");
    }

    // Top Memory Processes

    printf("\nTop Memory-Consuming Processes\n");

    if (info->process_status != 0)
    {
        printf("Process information unavailable.\n");
        return;
    }

    printf("Total Processes Discovered: %zu\n",
           info->process_count);

    if (info->top_process_count == 0)
    {
        printf("No process information available.\n");
        return;
    }

    for (size_t i = 0; i < info->top_process_count; i++)
    {
        const process_info_t *p = &info->top_processes[i];

        printf("\n%zu. %s\n",
               i + 1,
               p->name ? p->name : "Unavailable");

        printf("PID            : %ld\n", (long)p->pid);
        printf("Parent PID     : %ld\n", (long)p->ppid);
        printf("State          : %c\n", p->state);
        printf("UID            : %u\n", p->uid);
        printf("Threads        : %u\n", p->threads);

        printf("Virtual Memory : %.2f MB\n",
               (double)p->virtual_memory / (1024.0 * 1024.0));

        printf("Resident Memory: %.2f MB\n",
               (double)p->resident_memory / (1024.0 * 1024.0));
    }
}

/** Print available DMI fields, substituting text for missing values. */
static void display_firmware(const system_info_t *info)
{
    printf("\n%s\n", LINE);
    printf("                  FIRMWARE INFORMATION\n");
    printf("%s\n", LINE);

    if (info->firmware_status != 0)
    {
        printf("Firmware information unavailable.\n");
        return;
    }

    const firmware_info_t *f = &info->firmware;

    printf("BIOS Vendor       : %s\n",
           f->bios_vendor ? f->bios_vendor : "Unavailable");

    printf("BIOS Version      : %s\n",
           f->bios_version ? f->bios_version : "Unavailable");

    printf("BIOS Date         : %s\n",
           f->bios_date ? f->bios_date : "Unavailable");

    printf("\nSystem Information\n");

    printf("System Vendor     : %s\n",
           f->system_vendor ? f->system_vendor : "Unavailable");

    printf("Product Name      : %s\n",
           f->product_name ? f->product_name : "Unavailable");

    printf("Product Version   : %s\n",
           f->product_version ? f->product_version : "Unavailable");

    printf("\nMotherboard Information\n");

    printf("Board Vendor      : %s\n",
           f->board_vendor ? f->board_vendor : "Unavailable");

    printf("Board Name        : %s\n",
           f->board_name ? f->board_name : "Unavailable");

    printf("Board Version     : %s\n",
           f->board_version ? f->board_version : "Unavailable");

    printf("\nChassis Type      : %s\n",
           f->chassis_type ? f->chassis_type : "Unavailable");
}

/**
 * display_system_info - Print the collected module data as a terminal report.
 * @info: Read-only aggregate populated by collect_system_info().
 *
 * This function borrows the aggregate and does not allocate or release data.
 */
void display_system_info(const system_info_t *info)
{
    if (info == NULL)
    {
        printf("Invalid system information structure.\n");
        return;
    }

    printf("\n%s\n", LINE);
    printf("             LINUX SYSTEM INFORMATION REPORT\n");
    printf("%s\n", LINE);

    display_cpu(info);
    display_memory(info);
    display_storage(info);
    display_partitions(info);
    display_filesystems(info);
    display_processing(info);
    display_firmware(info);

    printf("\n%s\n", LINE);
    printf("                  REPORT COMPLETED\n");
    printf("%s\n", LINE);
}
