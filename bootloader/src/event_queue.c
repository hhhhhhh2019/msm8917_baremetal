#include "event_queue.h"
#include "task.h"

struct queue {
    u64 task;
    u64 mask;
    event_t events[CONFIG_EVENT_QUEUE_SIZE];
    u32 head;
    u32 tail;
};

static struct queue queues[CONFIG_MAX_EVENT_SUBSCRIBERS];

void event_subscribe(u64 event_mask) {
    size_t queue_id = -1;

    for (size_t i = 0; i < sizeof(queues) / sizeof(*queues); i++) {
        if (queues[i].task != 0)
            continue;
        queue_id = i;
        break;
    }

    if (queue_id == -1)
        return;

    queues[queue_id].task = task_current();
    queues[queue_id].mask = event_mask;
}

event_t event_wait() {
    size_t queue_id = -1;

    for (size_t i = 0; i < sizeof(queues) / sizeof(*queues); i++) {
        if (queues[i].task != task_current())
            continue;
        queue_id = i;
        break;
    }

    if (queue_id == -1)
        return EV_NONE;

    while (1) {
        u64 daif;
        asm volatile("mrs %0, daif; msr daifset, #15" : "=r"(daif)::"memory");

        if (queues[queue_id].head != queues[queue_id].tail) {
            event_t event = queues[queue_id].events[queues[queue_id].head];
            queues[queue_id].head =
                (queues[queue_id].head + 1) % CONFIG_EVENT_QUEUE_SIZE;
            asm volatile("msr daif, %0" ::"r"(daif) : "memory");
            return event;
        }

        task_block();
        asm volatile("msr daif, %0" ::"r"(daif) : "memory");
        task_yield();
    }
}

void event_send(event_t event) {
    for (size_t i = 0; i < sizeof(queues) / sizeof(*queues); i++) {
        if ((event & queues[i].mask) == 0 || queues[i].task == 0)
            continue;
        u32 next = (queues[i].tail + 1) % CONFIG_EVENT_QUEUE_SIZE;
        if (queues[i].head == next)
            continue;
        queues[i].events[queues[i].tail] = event;
        queues[i].tail                   = next;
        task_unblock(queues[i].task);
    }
}
