#ifndef BLOCK_DEVICE_H
#define BLOCK_DEVICE_H

/** Helpers for reading Linux block-device entries exposed through sysfs. */

/**
 * is_partition - Check whether a sysfs device directory is a partition.
 * @device_path: Path to the device directory.
 * Returns 1 for a partition, 0 when it is not a partition, or -1 on error.
 */
int is_partition(const char *device_path);

/** Print block-device directory names found directly under /sys/block. */
int discover_block_devices(void);

/** Read a decimal sysfs value that fits in unsigned int. */
int read_sysblock_info(const char *path, unsigned int *value);

#endif
