#ifndef TASK_H
#define TASK_H

#include <stdint.h>

void tasking_init(void);
int task_create(const char* name, void (*entry)(void));
void task_kill(int id);
void task_list(void);
uint32_t schedule(uint32_t current_esp);

#endif
