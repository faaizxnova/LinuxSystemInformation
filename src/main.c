#include "cpu.h"
#include "memory.h"
#include "storage.h"
#include "processing.h"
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
}