#include "cpu.h"
#include "memory.h"
#include "storage.h"
#include "processing.h"
#include "firmware.h"
#include "system_info.h"

#include <stdlib.h>
#include <stdio.h>

int main(void)
{
    system_info_t system = {0};

    if (collect_system_info(&system) != 0)
    {
        fprintf(stderr, "System information collection failed.\n");
        return 1;
    }

    printf("System information collection completed.\n");

    printf("CPU status       : %s\n",
           system.cpu_status == 0 ? "Success" : "Failed");

    printf("Memory status    : %s\n",
           system.memory_status == 0 ? "Success" : "Failed");

    printf("Storage status   : %s\n",
           system.storage_status == 0 ? "Success" : "Failed");

    printf("Partition status : %s\n",
           system.partition_status == 0 ? "Success" : "Failed");

    printf("Filesystem status: %s\n",
           system.filesystem_status == 0 ? "Success" : "Failed");

    printf("Firmware status  : %s\n",
           system.firmware_status == 0 ? "Success" : "Failed");

    printf("\nTotal processes discovered: %zu\n",
           system.process_count);

    printf("Top processes identified: %zu\n",
           system.top_process_count);

    free_system_info(&system);

    return 0;
}
