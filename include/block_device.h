#ifndef BLOCK_DEVICE_H
#define BLOCK_DEVICE_H

int is_partition(const char *device_path);
int discover_block_devices(void);
int read_sysblock_info(const char *path, unsigned int *value);

#endif
