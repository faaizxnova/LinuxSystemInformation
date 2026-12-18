#define _DEFAULT_SOURCE
#include "partition.h"
#include "block_device.h"
#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <dirent.h>

int read_sys_ull(const char * path, unsigned long long * value) {
    if(path == NULL) {
        perror("path is not defined\n");
        return -1;
    }

    FILE * fp = fopen(path, "r");
    char line[256];
    errno = 0;

    if(fgets(line, sizeof(line), fp) == NULL) {
        perror("error while reading\n");
        return -1;
    }
    
    char * end;
    *value = strtoull(line, &end, 10);

        if (line == end) {
        fprintf(stderr, "not found\n");

    }

    if (errno == ERANGE) {
        fprintf(stderr, "out of range\n");
    }

    while (isspace((unsigned char)*end))
        end++;

    if (*end != '\0') {
        fprintf(stderr, "Unexpected characters while reading\n");
        return -1;

    }

    return 0;
}

int read_partition_metadata(
    const char *partition_path,
    const char *parent_name,
    partition_info_t *partition
) {
    if (partition_path == NULL ||
        parent_name == NULL ||
        partition == NULL ||
        partition_path[0] == '\0' ||
        parent_name[0] == '\0') {
        return -1;
    }

    if (is_partition(partition_path) != 1) {
        fprintf(stderr, "Invalid partition path\n");
        return -1;
    }

    const char *last = strrchr(partition_path, '/');

    if (last == NULL || last[1] == '\0') {
        return -1;
    }

    const char *partition_name = last + 1;

    partition_info_t temp = {0};

    temp.name = malloc(strlen(partition_name) + 1);

    if (temp.name == NULL)
        goto cleanup;

    strcpy(temp.name, partition_name);

    temp.parent_device = malloc(strlen(parent_name) + 1);

    if (temp.parent_device == NULL)
        goto cleanup;

    strcpy(temp.parent_device, parent_name);

    char attr_path[PATH_MAX];
    int length;

    unsigned long long number;
    
    length = snprintf(
        attr_path,
        sizeof(attr_path),
        "%s/partition",
        partition_path
    );

    if (length < 0 || (size_t)length >= sizeof(attr_path))
        goto cleanup;

    if (read_sys_ull(attr_path, &number) != 0)
        goto cleanup;

    if (number == 0 || number > UINT_MAX)
        goto cleanup;

    temp.partition_number = (unsigned int)number;

    length = snprintf(
        attr_path,
        sizeof(attr_path),
        "%s/start",
        partition_path
    );

    if (length < 0 || (size_t)length >= sizeof(attr_path))
        goto cleanup;

    if (read_sys_ull(attr_path, &temp.start_sector) != 0)
        goto cleanup;

    length = snprintf(
        attr_path,
        sizeof(attr_path),
        "%s/size",
        partition_path
    );

    if (length < 0 || (size_t)length >= sizeof(attr_path))
        goto cleanup;

    if (read_sys_ull(attr_path, &temp.sector_count) != 0)
        goto cleanup;

    temp.capacityGiB = (double)(
        ((long double)temp.sector_count * 512.0L) /
        (1024.0L * 1024.0L * 1024.0L)
    );

    *partition = temp;

    return 0;

cleanup:
    free(temp.name);
    free(temp.parent_device);

    return -1;
}

int get_partition_info(
    partition_info_t **partitions,
    size_t *count
) {
    if (partitions == NULL || count == NULL)
        return -1;

    *partitions = NULL;
    *count = 0;

    DIR *block_dir = opendir("/sys/block");

    if (block_dir == NULL) {
        perror("opendir /sys/block");
        return -1;
    }

    struct dirent *device_entry;
    int result = 0;

    while ((device_entry = readdir(block_dir)) != NULL) {

        if (strcmp(device_entry->d_name, ".") == 0 ||
            strcmp(device_entry->d_name, "..") == 0)
            continue;

        char device_path[PATH_MAX];

        int length = snprintf(
            device_path,
            sizeof(device_path),
            "/sys/block/%s",
            device_entry->d_name
        );

        if (length < 0 ||
            (size_t)length >= sizeof(device_path))
            continue;

        struct stat info;

        if (stat(device_path, &info) == -1 ||
            !S_ISDIR(info.st_mode))
            continue;

        DIR *device_dir = opendir(device_path);

        if (device_dir == NULL)
            continue;

        struct dirent *partition_entry;

        while ((partition_entry = readdir(device_dir)) != NULL) {

            if (strcmp(partition_entry->d_name, ".") == 0 ||
                strcmp(partition_entry->d_name, "..") == 0)
                continue;

            char partition_path[PATH_MAX];

            length = snprintf(
                partition_path,
                sizeof(partition_path),
                "%s/%s",
                device_path,
                partition_entry->d_name
            );

            if (length < 0 ||
                (size_t)length >= sizeof(partition_path))
                continue;

            if (is_partition(partition_path) != 1)
                continue;

            partition_info_t current = {0};

            if (read_partition_metadata(
                    partition_path,
                    device_entry->d_name,
                    &current) != 0)
                continue;

            if (*count >= SIZE_MAX / sizeof(**partitions)) {
                free(current.name);
                free(current.parent_device);
                result = -1;
                break;
            }

            partition_info_t *temp = realloc(
                *partitions,
                (*count + 1) * sizeof(**partitions)
            );

            if (temp == NULL) {
                free(current.name);
                free(current.parent_device);
                result = -1;
                break;
            }

            *partitions = temp;

            (*partitions)[*count] = current;
            (*count)++;
        }

        closedir(device_dir);

        if (result != 0)
            break;
    }

    closedir(block_dir);

    return result;
}
