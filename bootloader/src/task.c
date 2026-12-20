#include "task.h"
#include "devices/gic.h"
#include "devices/qtimer.h"
#include "log.h"
#include "utils.h"

static task_t tasks[CONFIG_TASKS_MAX_COUNT];
u8 task_stacks[CONFIG_TASKS_MAX_COUNT][CONFIG_TASK_STACK_SIZE]
    __attribute__((aligned(16)));
static size_t curr_task;

struct registers* timer_handler(u32, struct registers* regs) {
    start_timer(100);
    return task_switch(regs);
}

static inline u64 get_cntpct(void) {
    u64 val;
    asm volatile("isb; mrs %0, cntpct_el0" : "=r"(val));
    return val;
}

static inline u64 get_cntfrq(void) {
    u64 val;
    asm volatile("mrs %0, cntfrq_el0" : "=r"(val));
    return val;
}

void task_system_init() {
    curr_task      = 0;
    tasks[0].state = TASK_READY;

    gic_unmask_interrupt(QTIMER_IRQ);
    set_irq_handler(QTIMER_IRQ, &timer_handler);

    start_timer(100);
}

struct registers* task_switch(struct registers* regs) {
    tasks[curr_task].regs = regs;

    u64 now = get_cntpct();

    for (size_t i = 0; i < CONFIG_TASKS_MAX_COUNT; i++) {
        if (tasks[i].state == TASK_SLEEP && now >= tasks[i].wake_tick) {
            tasks[i].state = TASK_READY;
        }
    }

    do {
        curr_task = (curr_task + 1) % CONFIG_TASKS_MAX_COUNT;
    } while (tasks[curr_task].state != TASK_READY);

    return tasks[curr_task].regs;
}

void task_exit() {
    asm volatile("msr daifset, #15" ::: "memory");
    tasks[curr_task].state = TASK_DEAD;
    asm volatile("msr daifclr, #15" ::: "memory");
    task_yield();
    while (1)
        asm volatile("wfi");
}

u64 task_create(void (*func)(void*), void* data) {
    size_t tid = 0;
    for (; tid < CONFIG_TASKS_MAX_COUNT && tasks[tid].state != TASK_DEAD; tid++)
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

    tasks[tid].state = TASK_READY;

    return tid;
}

void task_sleep_ms(u64 ms) {
    if (ms == 0)
        return task_yield();

    u64 ticks = (get_cntfrq() * ms) / 1000ULL;

    u64 daif;
    asm volatile("mrs %0, daif; msr daifset, #15" : "=r"(daif)::"memory");

    tasks[curr_task].state     = TASK_SLEEP;
    tasks[curr_task].wake_tick = get_cntpct() + ticks;

    asm volatile("msr daif, %0" ::"r"(daif) : "memory");

    task_yield();
}

void task_yield() {
    asm volatile("svc #0" ::: "memory");
}

u64 task_current() {
    return curr_task;
}

void task_block() {
    tasks[curr_task].state = TASK_BLOCKED;
}

void task_unblock(u64 task) {
    if (tasks[task].state == TASK_BLOCKED)
        tasks[task].state = TASK_READY;
}
