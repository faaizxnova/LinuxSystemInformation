#define _DEFAULT_SOURCE
#include "filesystem.h"
#include <mntent.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/statvfs.h>

/**
 * get_mount_info - Collect mount names and best-effort filesystem statistics.
 * @mounts: Receives an allocated array of mount records.
 * @count: Receives the number of records in the array.
 *
 * Each record owns its three duplicated strings. The caller owns those strings
 * and the array. Returns 0 on complete mount-table reading, or -1 on failure.
 */
int get_mount_info(mount_info_t **mounts, size_t *count)
{
    if (mounts == NULL || count == NULL)
        return -1;

    *mounts = NULL;
    *count = 0;

    size_t capacity = 0;

    FILE *fp = setmntent("/proc/mounts", "r");

    if (fp == NULL) {
        perror("setmntent");
        return -1;
    }

    struct mntent *entry;

    while ((entry = getmntent(fp)) != NULL) {

        mount_info_t current = {0};

        // Duplicate strings because getmntent() reuses its internal entry buffer.
        current.source = strdup(entry->mnt_fsname);
        current.mount_point = strdup(entry->mnt_dir);
        current.filesystem_type = strdup(entry->mnt_type);

        if (current.source == NULL ||
            current.mount_point == NULL ||
            current.filesystem_type == NULL) {

            free(current.source);
            free(current.mount_point);
            free(current.filesystem_type);

            goto error;
        }

        // statvfs() measures the mounted filesystem, not the backing device.
        struct statvfs stats;

        if (statvfs(current.mount_point, &stats) == 0 &&
            stats.f_frsize > 0) {

            uintmax_t block_size = stats.f_frsize;

            if (stats.f_blocks <= UINT64_MAX / block_size &&
                stats.f_bfree <= UINT64_MAX / block_size &&
                stats.f_bavail <= UINT64_MAX / block_size) {

                uint64_t total =
                    (uint64_t)(stats.f_blocks * block_size);

                uint64_t free_space =
                    (uint64_t)(stats.f_bfree * block_size);

                uint64_t available =
                    (uint64_t)(stats.f_bavail * block_size);

                if (free_space <= total) {

                    current.totalBytes = total;
                    current.freeBytes = free_space;
                    current.availableBytes = available;
                    current.usedBytes = total - free_space;

                    current.usage = total > 0
                        ? ((double)current.usedBytes / total) * 100.0
                        : 0.0;

                    current.stats_available = 1;
                }
            }
        }

        if (*count == capacity) {

            size_t new_capacity = capacity == 0
                ? 8
                : capacity * 2;

            if (new_capacity < capacity ||
                new_capacity > SIZE_MAX / sizeof(mount_info_t)) {

                free(current.source);
                free(current.mount_point);
                free(current.filesystem_type);

                goto error;
            }

            mount_info_t *temp = realloc(
                *mounts,
                new_capacity * sizeof(mount_info_t)
            );

            if (temp == NULL) {

                free(current.source);
                free(current.mount_point);
                free(current.filesystem_type);

                goto error;
            }

            *mounts = temp;
            capacity = new_capacity;
        }

        (*mounts)[*count] = current;
        (*count)++;
    }

    {
        int read_error = ferror(fp);
        endmntent(fp);

        if (read_error) {
            goto error_no_file;
        }
    }

    return 0;

error:
    endmntent(fp);

error_no_file:
    for (size_t i = 0; i < *count; i++) {
        free((*mounts)[i].source);
        free((*mounts)[i].mount_point);
        free((*mounts)[i].filesystem_type);
    }

    free(*mounts);

    *mounts = NULL;
    *count = 0;

    return -1;
}
