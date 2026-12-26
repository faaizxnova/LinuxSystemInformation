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

/**
 * read_sys_ull - Read an unsigned long long value from a sysfs attribute.
 * @path: Attribute path to open.
 * @value: Receives the parsed value on success.
 *
 * Returns 0 for a valid in-range number, or -1 for open, read, or parse errors.
 */
int read_sys_ull(const char * path, unsigned long long * value) {
    // Error : Reject null arguments before opening the attribute or writing output.
    if(path == NULL || value == NULL) {
        // Error : Do not use perror() when no failing system call established errno.
        fprintf(stderr, "path or output pointer is not defined\n");
        return -1;
    }

    FILE * fp = fopen(path, "r");

    // Error : Do not pass a failed fopen() result to fgets().
    if(fp == NULL) {
        perror("fopen");
        return -1;
    }

    char line[256];
    errno = 0;

    if(fgets(line, sizeof(line), fp) == NULL) {
        // Error : Report EOF/read failure directly because errno may be unchanged at EOF.
        fprintf(stderr, "unable to read value from %s\n", path);
        // Error : Close the opened sysfs file when its first read fails.
        fclose(fp);
        return -1;
    }
    
    char * start = line;
    char * end;

    while(isspace((unsigned char)*start))
        start++;

    // Error : Reject a negative value because sysfs partition attributes are unsigned.
    if(*start == '-') {
        fclose(fp);
        return -1;
    }

    // Error : Reset errno immediately before conversion so ERANGE belongs to strtoull().
    errno = 0;
    *value = strtoull(start, &end, 10);

    if (start == end) {
        fprintf(stderr, "not found\n");
        // Error : Reject a value with no numeric characters instead of returning success.
        fclose(fp);
        return -1;
    }

    if (errno == ERANGE) {
        fprintf(stderr, "out of range\n");
        // Error : Reject overflow reported by strtoull().
        fclose(fp);
        return -1;
    }

    while (isspace((unsigned char)*end))
        end++;

    if (*end != '\0') {
        fprintf(stderr, "Unexpected characters while reading\n");
        // Error : Close the stream when trailing input makes the value invalid.
        fclose(fp);
        return -1;

    }

    // Error : Release the sysfs stream after successfully parsing its value.
    fclose(fp);
    return 0;
}

/**
 * read_partition_metadata - Read the name, number, start, and size of a partition.
 * @partition_path: Partition directory in sysfs.
 * @parent_name: Name of the containing block device.
 * @partition: Receives allocated name strings and numeric metadata on success.
 *
 * The caller owns the allocated strings in @partition after a successful return.
 */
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

/**
 * get_partition_info - Discover partitions below the block devices in /sys/block.
 * @partitions: Receives the allocated result array.
 * @count: Receives the number of valid entries in that array.
 *
 * The caller owns the array and each entry's allocated strings. On allocation
 * failure, the valid partial array and count remain available for cleanup.
 */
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

    // Error : Distinguish a directory read failure from normal end-of-directory.
    while (1) {
        errno = 0;
        device_entry = readdir(block_dir);

        if (device_entry == NULL) {
            if (errno != 0)
                result = -1;
            break;
        }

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

        // Error : Detect failures while scanning this device's partition entries.
        while (1) {
            errno = 0;
            partition_entry = readdir(device_dir);

            if (partition_entry == NULL) {
                if (errno != 0)
                    result = -1;
                break;
            }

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

        // Error : Preserve a directory-close failure in the function result.
        if (closedir(device_dir) == -1)
            result = -1;

        if (result != 0)
            break;
    }

    // Error : Preserve a block-directory close failure in the function result.
    if (closedir(block_dir) == -1)
        result = -1;

    return result;
}
