#include "task.h"
#include "log.h"
#include "utils.h"

static task_t tasks[CONFIG_TASKS_MAX_COUNT];
u8 task_stacks[CONFIG_TASKS_MAX_COUNT][CONFIG_TASK_STACK_SIZE]
    __attribute__((aligned(16)));
static size_t curr_task;

void task_system_init() {
    curr_task       = 0;
    tasks[0].exists = 1;
}

struct registers* task_switch(struct registers* regs) {
    tasks[curr_task].regs = regs;

    do {
        curr_task = (curr_task + 1) % CONFIG_TASKS_MAX_COUNT;
    } while (!tasks[curr_task].exists);

    return tasks[curr_task].regs;
}

void task_exit() {
    tasks[curr_task].exists = 0;
    while (1)
        asm volatile("wfi");
}

void task_create(void (*func)(void*), void* data) {
    size_t tid = 0;
    for (; tid < CONFIG_TASKS_MAX_COUNT && tasks[tid].exists; tid++)
        ;

    if (tid == CONFIG_TASKS_MAX_COUNT) {
        // TODO: proper panic()
        printf("failed to create new task\n");
        hang();
    }

    void* top = (void*)task_stacks[tid] + CONFIG_TASK_STACK_SIZE;

    tasks[tid].regs       = top - sizeof(*tasks[tid].regs);
    tasks[tid].regs->sp   = (u64)top;
    tasks[tid].regs->elr  = (u64)func;
    tasks[tid].regs->spsr = 0x5;
    tasks[tid].regs->x0   = (u64)data;
    tasks[tid].regs->x30  = (u64)task_exit;

    tasks[tid].exists = 1;
}
