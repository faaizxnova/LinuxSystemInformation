#ifndef PARTITION_H
#define PARTITION_H

#include <stddef.h>

/** Partition metadata; allocated names and mount indices belong to the record. */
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

/** Read and validate an unsigned decimal sysfs attribute. */
int read_sys_ull(const char *path, unsigned long long *value);

/** Read one partition's sysfs metadata into a caller-owned record. */
int read_partition_metadata(const char *partition_path, const char *parent_name, partition_info_t *partition);

/**
 * get_partition_info - Discover partitions under /sys/block.
 * @partitions: Receives an allocated array and owned strings.
 * @count: Receives the valid entry count, including partial results on failure.
 * Returns 0 after a complete scan, or -1 on a read or allocation failure.
 */
int get_partition_info(partition_info_t **partitions, size_t *count);

#endif
