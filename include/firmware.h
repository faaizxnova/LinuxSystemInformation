#ifndef FIRMWARE_H
#define FIRMWARE_H

typedef struct
{
    char *bios_vendor;
    char *bios_version;
    char *bios_date;

    char *system_vendor;
    char *product_name;
    char *product_version;

    char *board_vendor;
    char *board_name;
    char *board_version;

    char *chassis_type;

} firmware_info_t;

/**
 * get_firmware_info - Replace owned firmware strings with a fresh DMI snapshot.
 * @firmware: Zero-initialized record or a record previously returned by this API.
 * Returns 0 when queried (individual fields may be unavailable), or -1 for NULL.
 */
int get_firmware_info(firmware_info_t *firmware);

/** Release all strings owned by a firmware record and clear its fields. */
void free_firmware_info(firmware_info_t *firmware);

#endif
