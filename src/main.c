#include "cpu.h"
#include "memory.h"
#include "storage.h"
#include "processing.h"
#include "firmware.h"

#include <stdio.h>
#include <stdlib.h>

int main(void) {
    process_info_t *processes = NULL;
size_t process_count = 0;

if (get_process_list(&processes, &process_count) == 0)
{
    printf("Total processes discovered: %zu\n", process_count);

    for (size_t i = 0; i < process_count; i++)
    {
        if (get_process_metadata(&processes[i]) != 0)
        {
            free(processes[i].name);
            processes[i].name = NULL;
            continue;
        }
    }

    process_info_t *top_processes = NULL;

    size_t top_count = get_top_memory_processes(
        processes,
        process_count,
        &top_processes,
        5
    );

    printf("\n========== TOP 5 MEMORY PROCESSES ==========\n");

    for (size_t i = 0; i < top_count; i++)
    {
        printf(
            "%zu. PID: %d | Name: %s | Memory: %.2f MB\n",
            i + 1,
            (int)top_processes[i].pid,
            top_processes[i].name,
            (double)top_processes[i].resident_memory /
                (1024.0 * 1024.0)
        );
    }

    free(top_processes);

    for (size_t i = 0; i < process_count; i++)
        free(processes[i].name);

    free(processes);
}
else
{
    printf("Failed to enumerate processes.\n");
}
firmware_info_t firmware = {0};

if (get_firmware_info(&firmware) == 0)
{
    printf("\n========== FIRMWARE INFORMATION ==========\n");

    printf("BIOS Vendor       : %s\n",
           firmware.bios_vendor ? firmware.bios_vendor : "Unavailable");

    printf("BIOS Version      : %s\n",
           firmware.bios_version ? firmware.bios_version : "Unavailable");

    printf("BIOS Date         : %s\n",
           firmware.bios_date ? firmware.bios_date : "Unavailable");

    printf("System Vendor     : %s\n",
           firmware.system_vendor ? firmware.system_vendor : "Unavailable");

    printf("Product Name      : %s\n",
           firmware.product_name ? firmware.product_name : "Unavailable");

    printf("Product Version   : %s\n",
           firmware.product_version ? firmware.product_version : "Unavailable");

    printf("Board Vendor      : %s\n",
           firmware.board_vendor ? firmware.board_vendor : "Unavailable");

    printf("Board Name        : %s\n",
           firmware.board_name ? firmware.board_name : "Unavailable");

    printf("Board Version     : %s\n",
           firmware.board_version ? firmware.board_version : "Unavailable");

    printf("Chassis Type      : %s\n",
           firmware.chassis_type ? firmware.chassis_type : "Unavailable");
}

free_firmware_info(&firmware);
return 0;
}