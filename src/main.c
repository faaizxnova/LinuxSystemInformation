#include "cpu.h"
#include "memory.h"
#include "storage.h"
#include "processing.h"
#include <stdio.h>

int main(void) {
    cpu_info_t cpu[11];
    mem_info_t mem;
    storage_info_t nvme = {0};
    system_uptime_t sysUp = {0};
    load_average_t loadAvg = {0};

    get_cpu_info(cpu);
    get_mem_info(&mem);
    get_storage_info(&nvme);
    get_system_uptime(&sysUp);
    get_load_average(&loadAvg);

    //displayInfoCPU(cpu);
    //displayInfoMemory(&mem);
    //displayInfoStorage(&nvme);

    //discover_block_devices();

    // printf("NVMe: %d\n",
    //     is_partition("/sys/block/nvme0n1"));

    // printf("Partition 6: %d\n",
    //     is_partition("/sys/block/nvme0n1/nvme0n1p6"));

    // printf("ZRAM: %d\n",
    //     is_partition("/sys/block/zram0"));
    
    // read_sys_ull("/sys/block/nvme0n1/nvme0n1p6/partition", &value);
    // printf("\n%llu", value);
    // read_sys_ull("/sys/block/nvme0n1/nvme0n1p6/start", &value);
    // printf("\n%llu", value);
    // read_sys_ull("/sys/block/nvme0n1/nvme0n1p6/size", &value);
    // printf("\n%llu", value);
    
    printf("%lf %lf %lf %u/%u %u", loadAvg.load_1min, loadAvg.load_5min, loadAvg.load_15min, loadAvg.runnable_processes, loadAvg.total_processes, loadAvg.last_pid);
    return 0;
}
