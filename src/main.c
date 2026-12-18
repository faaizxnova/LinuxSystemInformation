#include "cpu.h"
#include "memory.h"
#include "storage.h"

int main(void) {
    unsigned long long value = 0;

    cpu_info_t cpu[11];
    mem_info_t mem;
    storage_info_t nvme = {0};

    get_cpu_info(cpu);
    get_mem_info(&mem);
    get_storage_info(&nvme);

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
    
    return 0;
}
