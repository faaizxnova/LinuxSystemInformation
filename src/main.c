#include "cpu.h"
#include "memory.h"
#include "storage.h"
#include "processing.h"
#include "firmware.h"
#include "system_info.h"
#include "display.h"

#include <stdlib.h>
#include <stdio.h>

/**
 * main - Collect, display, and release one Linux system information snapshot.
 *
 * Returns 0 after a report is displayed, or 1 if aggregate collection fails.
 */
int main(void)
{
           system_info_t system = {0};

    printf("Collecting Linux system information...\n");

    if (collect_system_info(&system) != 0)
    {
        fprintf(stderr, "System information collection failed.\n");
        return 1;
    }

    display_system_info(&system);

    free_system_info(&system);

    return 0;
}
