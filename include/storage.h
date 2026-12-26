#ifndef STORAGE_H
#define STORAGE_H

/** Filesystem usage and parent block-device capacity measurements. */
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

/**
 * get_storage_info - Collect details for a mounted block-backed filesystem.
 * @stg: Zero-initialized record or a prior result; owns model after collection.
 * Returns 0 on complete collection, or -1 on error.
 */
int get_storage_info(storage_info_t *stg);

/** Print a collected storage record without taking ownership of its model. */
void displayInfoStorage(storage_info_t *nvme);

#endif
