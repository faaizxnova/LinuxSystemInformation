#ifndef STORAGE_H
#define STORAGE_H

typedef struct {
    double totalGiB;
    double freeGiB;
    double availableGiB;
    double usedGiB;
    double usage;
    double capacity;

    unsigned long long secCount;

    unsigned int logical_block_size;
    unsigned int physical_block_size;

    char * model;

} storage_info_t;

int get_storage_info(storage_info_t *stg);
void displayInfoStorage(storage_info_t *nvme);

#endif
