#ifndef FILESYSTEM_H
#define FILESYSTEM_H

#include <stddef.h>
#include <stdint.h>

typedef struct {
    char *source;
    char *mount_point;
    char *filesystem_type;

    uint64_t totalBytes;
    uint64_t freeBytes;
    uint64_t availableBytes;
    uint64_t usedBytes;

    double usage;

    int stats_available;

} mount_info_t;

int get_mount_info(mount_info_t **mounts, size_t *count);

#endif
