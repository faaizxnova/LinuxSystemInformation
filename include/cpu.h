#ifndef CPU_H
#define CPU_H

typedef struct {
    double clock;
    char* v_id;
    char* mname;
    unsigned int logical_pross;
} cpu_info_t;

int get_cpu_info(cpu_info_t *cpu);
void displayInfoCPU(cpu_info_t *cpu);

#endif
