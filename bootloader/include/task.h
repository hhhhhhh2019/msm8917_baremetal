#ifndef TASK_H_
#define TASK_H_

#include "interrupts/interrupts.h"

typedef enum {
    TASK_DEAD = 0,
    TASK_READY,
    TASK_SLEEP,
    TASK_BLOCKED,
} task_state_t;

typedef struct {
    struct registers* regs;
    task_state_t state;
    u32 wake_tick;
} task_t;

void task_system_init();

void task_create(void (*func)(void*), void* data);
void task_exit();
void task_yield();
void task_sleep_ms(u64 ms);
struct registers* task_switch(struct registers*);

#endif
