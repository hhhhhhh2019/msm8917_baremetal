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
    u64 wake_tick;
} task_t;

void task_system_init();

u64 task_create(void (*func)(void*), void* data);
void task_exit();
void task_yield();
void task_sleep_ms(u64 ms);
struct registers* task_switch(struct registers*);
void task_block();
void task_unblock(u64 task);

u64 task_current();

#endif
