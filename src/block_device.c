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

int read_sysblock_info(const char * path, unsigned int * value) {
    FILE * fp =  fopen(path, "r");

    if(fp == NULL) {
        perror("file is not opening\n");
        return -1;
    }

    char line[256];

    fgets(line, sizeof(line), fp);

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

int discover_block_devices(void) {
    DIR * dir = opendir("/sys/block");

    if(dir == NULL) {
        perror("opendir");
        return -1;
    }

    struct dirent * entry;
    struct stat info;
    char path[PATH_MAX];

    while((entry = readdir(dir)) != NULL) {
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
