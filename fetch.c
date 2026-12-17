#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <stdlib.h>
#include <errno.h>
#include <limits.h>
#include <mntent.h>
#include <sys/statvfs.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <dirent.h>
#include <unistd.h>
#include <stdint.h>

typedef struct {
    double clock;
    char* v_id;
    char* mname;
    unsigned int logical_pross;
} cpu_info_t;

typedef struct {
    unsigned long long memTot;
    unsigned long long memFree;
    unsigned long long memAvail;
    unsigned long long buffer;
    unsigned long long cached;
    unsigned long long swapTot;
    unsigned long long swapFree;
} mem_info_t;

typedef struct {
    double totalGiB;
    double freeGiB;
    double availableGiB;
    double usedGiB;
    double usage;
    double capacity;

    unsigned long long secCount;

    unsigned int logical_block_size;
    unsigned int physical_block_size;

    char * model;

} storage_info_t;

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

int get_cpu_info(cpu_info_t * cpu) {
    FILE* fp;
    char line[256];
    char* info[4] = {"processor", "vendor_id", "model name", "cpu MHz"};
    int iter = 0;
    int i = 0;
    
    fp = fopen("/proc/cpuinfo", "r");

    if(fp == NULL) {
        perror("fopen\n");
        return -1;
    } 

    while(fgets(line, sizeof(line), fp) != NULL) {
        while(strncmp(line, info[i], strlen(info[i])) == 0) {
                char* parse = strchr(line, ':');
                char* end;
                parse ++;
                while(isspace((unsigned char)* parse)) parse ++;
                
                if(i == 1) {
                    cpu[iter].v_id = malloc(strlen(parse) + 1);
                    strncpy(cpu[iter].v_id, parse, strlen(parse));
                } if(i == 2) {
                    cpu[iter].mname = malloc(strlen(parse) + 1);
                    strncpy(cpu[iter].mname, parse, strlen(parse));
                } if(i == 3) {
                    cpu[iter].clock = strtod(parse, &end);
                    iter ++;
                    i = -1;
                } if(i == 0) {
                    cpu[iter].logical_pross = atoi(parse);
                } 
                
            i ++;
            
            if(iter == 11) return 0;
        }
    }

    return 0;
}

int get_mem_info(mem_info_t * mem) {
    FILE *fp;

    fp = fopen("/proc/meminfo", "r");

    if(fp == NULL) {
        perror("file is not open");
        return -1;
    }

    char line[256];
    char* memory[7] = {"MemTotal", "MemFree", "MemAvailable", "Buffers", "Cached", "SwapTotal", "SwapFree"};

    int i = 0;

    while(fgets(line, sizeof(line), fp) != NULL) {
        while(strncmp(line, memory[i], strlen(memory[i])) == 0) {
            char* parse = strchr(line, ':');
            char* end;

            parse ++;

            while(isspace((unsigned char) *parse)) parse ++;

            if(i == 0) mem -> memTot = strtoull(parse, &end, 10) / 1024;
            if(i == 1) mem -> memFree = strtoull(parse, &end, 10) / 1024; 
            if(i == 2) mem -> memAvail = strtoull(parse, &end, 10) / 1024; 
            if(i == 3) mem -> buffer = strtoull(parse, &end, 10) / 1024; 
            if(i == 4) mem -> cached = strtoull(parse, &end, 10) / 1024; 
            if(i == 5) mem -> swapTot = strtoull(parse, &end, 10) / 1024; 
            if(i == 6) mem -> swapFree = strtoull(parse, &end, 10) / 1024; 
            
            i ++;

            if(i == 7) return 0;
        }
    }

    return 0;
}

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

void displayInfoCPU(cpu_info_t * cpu) {
    for(int i = 0; i < 11; ++ i) {
        printf("\n%d\n", i + 1);
        printf("Processor : %d\n", cpu[i].logical_pross);
        printf("Vendor ID : %s", cpu[i].v_id);
        printf("Model name : %s", cpu[i].mname);
        printf("Clock : %.3f", cpu[i].clock);
        printf("\n==========================");
    }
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

void displayInfoMemory(mem_info_t * mem) {
    printf("Memory Total : %llu\n", mem -> memTot);
    printf("Memory Free : %llu\n", mem -> memFree);
    printf("Memory Available : %llu\n", mem -> memAvail);
    printf("Buffer : %llu\n", mem -> buffer);
    printf("Cached : %llu\n", mem -> cached);
    printf("Swap Total : %llu\n", mem -> swapTot);
    printf("Swap Total : %llu\n", mem -> swapFree);
    printf("\n==========================");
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

int main(void) {
    unsigned long long value = 0;

    cpu_info_t cpu[11];
    mem_info_t mem;
    storage_info_t nvme = {0};

    get_cpu_info(cpu);
    get_mem_info(&mem);
    get_storage_info(&nvme);

    //displayInfoCPU(cpu);
    //displayInfoMemory(&mem);
    //displayInfoStorage(&nvme);

    //discover_block_devices();

    // printf("NVMe: %d\n",
    //     is_partition("/sys/block/nvme0n1"));

    // printf("Partition 6: %d\n",
    //     is_partition("/sys/block/nvme0n1/nvme0n1p6"));

    // printf("ZRAM: %d\n",
    //     is_partition("/sys/block/zram0"));
    
    // read_sys_ull("/sys/block/nvme0n1/nvme0n1p6/partition", &value);
    // printf("\n%llu", value);
    // read_sys_ull("/sys/block/nvme0n1/nvme0n1p6/start", &value);
    // printf("\n%llu", value);
    // read_sys_ull("/sys/block/nvme0n1/nvme0n1p6/size", &value);
    // printf("\n%llu", value);
    
    return 0;
}
