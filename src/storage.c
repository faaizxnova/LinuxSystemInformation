#define _DEFAULT_SOURCE
#include "storage.h"
#include "block_device.h"
#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <mntent.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/statvfs.h>

int get_storage_info(storage_info_t *stg)
{
    FILE *fp1 = NULL;
    FILE *fp2 = NULL;
    FILE *fp3 = NULL;


    int result = -1;
    char line[256];
    char *end;

    const long double conversion =
        1024.0L * 1024.0L * 1024.0L;

    fp1 = setmntent("/proc/mounts", "r");
    fp2 = fopen("/sys/block/nvme0n1/device/model", "r");
    fp3 = fopen("/sys/block/nvme0n1/size", "r");

    if (fp1 == NULL || fp2 == NULL || fp3 == NULL) {
        perror("Opening storage interfaces");
        goto cleanup;
    }

    struct mntent *mnt;
    int found = 0;

    while ((mnt = getmntent(fp1)) != NULL) {

        if (strcmp(mnt->mnt_fsname, "/dev/nvme0n1p6") != 0)
            continue;

        struct statvfs info;

        if (statvfs(mnt->mnt_dir, &info) == -1) {
            perror("statvfs");
            goto cleanup;
        }

        if (info.f_frsize != 0 &&
            info.f_blocks > ULLONG_MAX / info.f_frsize) {
            fprintf(stderr, "Filesystem capacity overflow\n");
            goto cleanup;
        }

        unsigned long long total =
            (unsigned long long)info.f_blocks * info.f_frsize;

        unsigned long long free_space =
            (unsigned long long)info.f_bfree * info.f_frsize;

        unsigned long long available =
            (unsigned long long)info.f_bavail * info.f_frsize;

        if (free_space > total) {
            fprintf(stderr, "Invalid filesystem statistics\n");
            goto cleanup;
        }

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

    if (!found) {
        fprintf(stderr, "Target filesystem not found\n");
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

    if(read_sysblock_info("/sys/block/nvme0n1/queue/physical_block_size", &value) == -1) {
        fprintf(stderr, "some error happen\n");
        return -1;
    }

    stg -> physical_block_size = value;

    if(read_sysblock_info("/sys/block/nvme0n1/queue/logical_block_size", &value) == -1) {
        fprintf(stderr, "some error happen\n");
        return -1;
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

    if (result != 0) {
        free(stg->model);
        stg->model = NULL;
    }

    return result;
}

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
