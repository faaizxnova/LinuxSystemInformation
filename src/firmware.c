#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "firmware.h"

#define DMI_PATH "/sys/class/dmi/id/"

/**
 * read_dmi_attribute - Read one optional text attribute from the DMI sysfs tree.
 * @attribute: Attribute filename relative to DMI_PATH.
 *
 * Returns an allocated, newline-trimmed string, or NULL when the attribute is
 * unavailable or cannot be read. The caller owns a returned string.
 */
static char *read_dmi_attribute(const char *attribute)
{
    char path[256];

    int length = snprintf(
        path,
        sizeof(path),
        "%s%s",
        DMI_PATH,
        attribute
    );

    if (length < 0 || (size_t)length >= sizeof(path))
        return NULL;

    FILE *fp = fopen(path, "r");

    if (fp == NULL)
        return NULL;

    char buffer[512];

    if (fgets(buffer, sizeof(buffer), fp) == NULL)
    {
        fclose(fp);
        return NULL;
    }

    fclose(fp);

    buffer[strcspn(buffer, "\r\n")] = '\0';

    if (buffer[0] == '\0')
        return NULL;

    char *value = malloc(strlen(buffer) + 1);

    if (value == NULL)
        return NULL;

    strcpy(value, buffer);

    return value;
}

/**
 * get_firmware_info - Collect optional BIOS, system, board, and chassis strings.
 * @firmware: Zero-initialized destination or a prior result from this function.
 *
 * Replaces owned strings in the destination. Missing or inaccessible DMI
 * attributes remain NULL; returns -1 only for a null destination.
 */
int get_firmware_info(firmware_info_t *firmware)
{
    if (firmware == NULL)
        return -1;

    // Error : Release fields from a previous collection before overwriting their pointers.
    free_firmware_info(firmware);

    firmware->bios_vendor = NULL;
    firmware->bios_version = NULL;
    firmware->bios_date = NULL;

    firmware->system_vendor = NULL;
    firmware->product_name = NULL;
    firmware->product_version = NULL;

    firmware->board_vendor = NULL;
    firmware->board_name = NULL;
    firmware->board_version = NULL;

    firmware->chassis_type = NULL;

    firmware->bios_vendor = read_dmi_attribute("bios_vendor");
    firmware->bios_version = read_dmi_attribute("bios_version");
    firmware->bios_date = read_dmi_attribute("bios_date");

    firmware->system_vendor = read_dmi_attribute("sys_vendor");
    firmware->product_name = read_dmi_attribute("product_name");
    firmware->product_version = read_dmi_attribute("product_version");

    firmware->board_vendor = read_dmi_attribute("board_vendor");
    firmware->board_name = read_dmi_attribute("board_name");
    firmware->board_version = read_dmi_attribute("board_version");

    firmware->chassis_type = read_dmi_attribute("chassis_type");

    return 0;
}

/**
 * free_firmware_info - Release all strings owned by a firmware record.
 * @firmware: Record to clear; NULL is accepted.
 */
void free_firmware_info(firmware_info_t *firmware)
{
    if (firmware == NULL)
        return;

    free(firmware->bios_vendor);
    free(firmware->bios_version);
    free(firmware->bios_date);

    free(firmware->system_vendor);
    free(firmware->product_name);
    free(firmware->product_version);

    free(firmware->board_vendor);
    free(firmware->board_name);
    free(firmware->board_version);

    free(firmware->chassis_type);

    memset(firmware, 0, sizeof(*firmware));
}
