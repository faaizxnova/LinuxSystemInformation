#ifndef PARTITION_H
#define PARTITION_H

#include <stddef.h>

typedef struct {
    char *name;
    char *parent_device;

    unsigned int partition_number;

    unsigned long long start_sector;
    unsigned long long sector_count;

    double capacityGiB;

    size_t mount_count;
    size_t *mount_indices;

} partition_info_t;

int read_sys_ull(const char *path, unsigned long long *value);
int read_partition_metadata(const char *partition_path, const char *parent_name, partition_info_t *partition);
int get_partition_info(partition_info_t **partitions, size_t *count);

#endif
