#ifndef TASK_H_
#define TASK_H_

#include "interrupts/interrupts.h"

typedef struct {
    struct registers* regs;
    u8 exists;
} task_t;

void task_system_init();

void task_create(void (*func)(void*), void* data);
void task_exit();
struct registers* task_switch(struct registers*);

#endif
