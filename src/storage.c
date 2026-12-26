#define _DEFAULT_SOURCE
#include "storage.h"
#include "block_device.h"
#include "partition.h"
#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <mntent.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/statvfs.h>
#include <sys/stat.h>
#include <unistd.h>

/**
 * get_storage_info - Collect storage attributes for a mounted block-backed filesystem.
 * @stg: Zero-initialized destination, or a previously populated result.
 *
 * This function owns the model string stored in @stg and releases an older
 * value before replacing it. Returns 0 on complete collection, or -1 on error.
 */
int get_storage_info(storage_info_t *stg)
{
    // Error : Reject a null destination before accessing storage fields.
    if (stg == NULL)
        return -1;

    // Error : Release a previous model string before a repeated collection overwrites it.
    free(stg->model);
    stg->model = NULL;

    FILE *fp1 = NULL;
    FILE *fp2 = NULL;
    FILE *fp3 = NULL;
    partition_info_t *partitions = NULL;
    size_t partition_count = 0;

    int result = -1;
    char line[256];
    char *end;
    char device_path[PATH_MAX];
    char model_path[PATH_MAX];
    char size_path[PATH_MAX];
    char physical_path[PATH_MAX];
    char logical_path[PATH_MAX];

    const long double conversion =
        1024.0L * 1024.0L * 1024.0L;

    fp1 = setmntent("/proc/mounts", "r");
    if (fp1 == NULL) {
        perror("setmntent /proc/mounts");
        goto cleanup;
    }

    // Partition metadata maps a mounted partition name to its parent block device.
    get_partition_info(&partitions, &partition_count);

    struct mntent *mnt;
    int found = 0;

    // Prefer the root filesystem; if it is not directly block-backed, try another mounted block filesystem.
    for (int pass = 0; pass < 2 && !found; pass++) {
        rewind(fp1);

        while ((mnt = getmntent(fp1)) != NULL) {
            int is_root = strcmp(mnt->mnt_dir, "/") == 0;

            if ((pass == 0 && !is_root) || (pass == 1 && is_root))
                continue;

            // Error : Select an available mounted /dev source instead of fixed nvme0n1 and p6 names.
            if (strncmp(mnt->mnt_fsname, "/dev/", 5) != 0)
                continue;

            const char *mounted_name = strrchr(mnt->mnt_fsname, '/');
            if (mounted_name == NULL || mounted_name[1] == '\0')
                continue;
            mounted_name++;

            const char *parent_name = mounted_name;
            for (size_t i = 0; i < partition_count; i++) {
                if (strcmp(partitions[i].name, mounted_name) == 0) {
                    parent_name = partitions[i].parent_device;
                    break;
                }
            }

            int length = snprintf(
                device_path,
                sizeof(device_path),
                "/sys/block/%s",
                parent_name
            );

            if (length < 0 || (size_t)length >= sizeof(device_path))
                continue;

            struct stat device_info;
            if (stat(device_path, &device_info) == -1 ||
                !S_ISDIR(device_info.st_mode))
                continue;

            // Error : Reuse the path-length variable in this candidate-selection scope.
            length = snprintf(model_path, sizeof(model_path),
                              "/sys/block/%s/device/model", parent_name);
            if (length < 0 || (size_t)length >= sizeof(model_path))
                continue;

            length = snprintf(size_path, sizeof(size_path),
                              "/sys/block/%s/size", parent_name);
            if (length < 0 || (size_t)length >= sizeof(size_path))
                continue;

            length = snprintf(physical_path, sizeof(physical_path),
                              "/sys/block/%s/queue/physical_block_size", parent_name);
            if (length < 0 || (size_t)length >= sizeof(physical_path))
                continue;

            length = snprintf(logical_path, sizeof(logical_path),
                              "/sys/block/%s/queue/logical_block_size", parent_name);
            if (length < 0 || (size_t)length >= sizeof(logical_path))
                continue;

            // Skip virtual or inaccessible devices that do not expose the storage attributes used below.
            if (access(model_path, R_OK) == -1 || access(size_path, R_OK) == -1 ||
                access(physical_path, R_OK) == -1 || access(logical_path, R_OK) == -1)
                continue;

            struct statvfs info;
            // Error : Continue to another mounted candidate when this mount has no statistics.
            if (statvfs(mnt->mnt_dir, &info) == -1)
                continue;

            // Error : Check each block count before multiplying it by the fragment size.
            if (info.f_frsize != 0 &&
                (info.f_blocks > ULLONG_MAX / info.f_frsize ||
                 info.f_bfree > ULLONG_MAX / info.f_frsize ||
                 info.f_bavail > ULLONG_MAX / info.f_frsize)) {
                fprintf(stderr, "Filesystem capacity overflow\n");
                goto cleanup;
            }

            unsigned long long total =
                (unsigned long long)info.f_blocks * info.f_frsize;
            unsigned long long free_space =
                (unsigned long long)info.f_bfree * info.f_frsize;
            unsigned long long available =
                (unsigned long long)info.f_bavail * info.f_frsize;

            // Error : Skip inconsistent filesystem statistics without aborting discovery.
            if (free_space > total)
                continue;

            stg->totalGiB = (double)(total / conversion);
            stg->freeGiB = (double)(free_space / conversion);
            stg->availableGiB = (double)(available / conversion);
            stg->usedGiB = (double)((total - free_space) / conversion);
            stg->usage = total > 0
                ? ((double)(total - free_space) / (double)total) * 100.0
                : 0.0;

            found = 1;
            break;
        }

        if (ferror(fp1)) {
            fprintf(stderr, "Unable to read mount table\n");
            goto cleanup;
        }
    }

    if (!found) {
        fprintf(stderr, "No mounted block-backed filesystem found\n");
        goto cleanup;
    }

    fp2 = fopen(model_path, "r");
    fp3 = fopen(size_path, "r");
    if (fp2 == NULL || fp3 == NULL) {
        perror("Opening selected storage interfaces");
        goto cleanup;
    }

    if (fgets(line, sizeof(line), fp2) == NULL) {
        fprintf(stderr, "Unable to read device model\n");
        goto cleanup;
    }

    line[strcspn(line, "\r\n")] = '\0';

    size_t len = strlen(line);

    while (len > 0 && isspace((unsigned char)line[len - 1]))
        line[--len] = '\0';

    stg->model = malloc(len + 1);

    if (stg->model == NULL) {
        perror("malloc");
        goto cleanup;
    }

    memcpy(stg->model, line, len + 1);

    if (fgets(line, sizeof(line), fp3) == NULL) {
        fprintf(stderr, "Unable to read sector count\n");
        goto cleanup;
    }

    char *start = line;

    while (isspace((unsigned char)*start))
        start++;

    if (*start == '-') {
        fprintf(stderr, "Negative sector count is invalid\n");
        goto cleanup;
    }

    errno = 0;

    stg->secCount = strtoull(start, &end, 10);

    if (start == end) {
        fprintf(stderr, "No valid sector count found\n");
        goto cleanup;
    }

    if (errno == ERANGE) {
        fprintf(stderr, "Sector count out of range\n");
        goto cleanup;
    }

    while (isspace((unsigned char)*end))
        end++;

    if (*end != '\0') {
        fprintf(stderr, "Unexpected characters in sector count\n");
        goto cleanup;
    }

    if (stg->secCount > ULLONG_MAX / 512ULL) {
        fprintf(stderr, "Device capacity overflow\n");
        goto cleanup;
    }

    unsigned long long bytesTotal = stg->secCount * 512ULL;

    stg->capacity = (double)((long double)bytesTotal / conversion);

    unsigned int value = 0;

    if(read_sysblock_info(physical_path, &value) == -1) {
        fprintf(stderr, "some error happen\n");
        // Error : Use common cleanup so open streams and the model allocation are released.
        goto cleanup;
    }

    stg -> physical_block_size = value;

    if(read_sysblock_info(logical_path, &value) == -1) {
        fprintf(stderr, "some error happen\n");
        // Error : Use common cleanup so open streams and the model allocation are released.
        goto cleanup;
    }

    stg -> logical_block_size = value;

    result = 0;

cleanup:

    if (fp1 != NULL)
        endmntent(fp1);

    if (fp2 != NULL)
        fclose(fp2);

    if (fp3 != NULL)
        fclose(fp3);

    for (size_t i = 0; i < partition_count; i++) {
        free(partitions[i].name);
        free(partitions[i].parent_device);
        free(partitions[i].mount_indices);
    }
    free(partitions);

    if (result != 0) {
        free(stg->model);
        stg->model = NULL;
    }

    return result;
}

/**
 * displayInfoStorage - Print storage values from a collected storage record.
 * @nvme: Caller-owned record; this function does not manage its model string.
 */
void displayInfoStorage(storage_info_t * nvme) {
    printf("Model : %s\n", nvme -> model);
    printf("Storage Total : %f\n", nvme -> totalGiB);
    printf("Storage Free : %f\n", nvme -> freeGiB);
    printf("Storage Available : %f\n", nvme -> availableGiB);
    printf("Used : %f\n", nvme -> usedGiB);
    printf("Usage : %f\n", nvme -> usage);
    printf("Capacity : %f\n", nvme -> capacity);
    printf("Sector Count : %llu\n", nvme -> secCount);
    printf("Physical Block : %u\n", nvme -> physical_block_size);
    printf("Logical Block : %u\n", nvme -> logical_block_size);
    printf("\n==========================");
}
