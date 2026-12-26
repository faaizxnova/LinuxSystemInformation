#define _DEFAULT_SOURCE
#include "block_device.h"
#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

/**
 * read_sysblock_info - Read one unsigned block-device attribute from sysfs.
 * @path: Sysfs attribute path to read.
 * @value: Receives the parsed value on success.
 *
 * Returns 0 for a valid value representable as unsigned int, or -1 on error.
 */
int read_sysblock_info(const char * path, unsigned int * value) {
    // Error : Reject null arguments before opening a path or writing a result.
    if(path == NULL || value == NULL) {
        return -1;
    }

    // Sysfs attributes are exposed as text files, so read one bounded line.
    FILE * fp =  fopen(path, "r");

    if(fp == NULL) {
        perror("file is not opening\n");
        return -1;
    }

    char line[256];

    // Error : Check the read before parsing line, which is otherwise uninitialized.
    if(fgets(line, sizeof(line), fp) == NULL) {
        fclose(fp);
        return -1;
    }

    fclose(fp);

    char * start = line;
    char * end;

    while(isspace((unsigned int) *start)) start ++;

    if(*start == '-' || *start == '\0') {
        return -1;
    }

    errno = 0;

    unsigned long result = strtoul(start, &end, 10);

    if(*end == *start || errno == ERANGE || result > UINT_MAX) {
        return -1;
    }

    while(isspace((unsigned int) *end)) end ++;

    if(*end != '\0') {
        return -1;
    }

    *value = result;

    return 0;
}

/**
 * is_partition - Check whether a sysfs device directory has a partition file.
 * @device_path: Device directory under /sys/block.
 *
 * Returns 1 for a partition, 0 when the marker is absent, or -1 on error.
 */
int is_partition(const char * device_path) {
    if(device_path == NULL) {
        return -1;
    }

    char path[PATH_MAX];

    int length = snprintf(path, sizeof(path), "%s/partition", device_path);

    if(length < 0 || (size_t)length >= sizeof(path)) {
        return -1;
    }

    if(access(path, F_OK) == 0) {
        return 1;
    }

    if(errno == ENOENT) {
        return 0;
    }

    return -1;
}

/**
 * discover_block_devices - Print block-device directories found under /sys/block.
 *
 * Returns 0 after a complete directory scan, or -1 if opening, reading, or
 * closing the directory fails.
 */
int discover_block_devices(void) {
    DIR * dir = opendir("/sys/block");

    if(dir == NULL) {
        perror("opendir");
        return -1;
    }

    struct dirent * entry;
    struct stat info;
    char path[PATH_MAX];

    // Error : Reset errno before each readdir() so a read failure cannot look like normal EOF.
    while(1) {
        errno = 0;
        entry = readdir(dir);

        if(entry == NULL) {
            if(errno != 0) {
                closedir(dir);
                return -1;
            }
            break;
        }

        if(strcmp(entry -> d_name, ".") == 0 || strcmp(entry -> d_name, "..") == 0) {
            continue;
        }

        int length = snprintf(path, sizeof(path), "/sys/block/%s", entry -> d_name);

        if(length < 0 || (size_t)length >= sizeof(path)) continue;

        if(stat(path, &info) == -1) continue;

        if(!S_ISDIR(info.st_mode)) continue;
        
        printf("Block Devices : %s\n", entry -> d_name);
    }

    if(closedir(dir) == -1) {
        perror("closedir");
        return -1;
    }

    return 0;
}
