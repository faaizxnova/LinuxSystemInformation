
#ifndef DISPLAY_H
#define DISPLAY_H

#include "system_info.h"

/** Print the collected system snapshot; the aggregate remains caller-owned. */
void display_system_info(const system_info_t *info);

#endif
