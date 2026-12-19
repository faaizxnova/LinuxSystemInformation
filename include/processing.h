#ifndef PROCESSING_H
#define PROCESSING_H

typedef struct
{
    double uptime_seconds;
    double idle_seconds;

} system_uptime_t;

int get_system_uptime(system_uptime_t *uptime);

#endif