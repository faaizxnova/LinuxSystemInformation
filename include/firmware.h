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

int get_firmware_info(firmware_info_t *firmware);

void free_firmware_info(firmware_info_t *firmware);

#endif