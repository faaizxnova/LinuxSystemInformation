#ifndef FILESYSTEM_H
#define FILESYSTEM_H

#include <stddef.h>
#include <stdint.h>

/** One mount-table entry and its best-effort statvfs() measurements. */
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

/**
 * get_mount_info - Collect mount entries and filesystem statistics.
 * @mounts: Receives an allocated array and its owned strings.
 * @count: Receives the number of entries.
 * Returns 0 on complete mount-table reading, or -1 on failure.
 */
int get_mount_info(mount_info_t **mounts, size_t *count);

#endif
