#include "interrupts/interrupts.h"
#include "devices/gic.h"
#include "graphics/fb.h"
#include "log.h"
#include "task.h"

static irq_handler irq_handlers[512] = {0};

struct registers* int_sync_handler(struct registers* regs, u64 esr, u64 elr,
                                   u64 spsr, u64 far) {
    if ((esr >> 26) == 0x15) {
        return task_switch(regs);
    }

    printf("\nsynchronous: esr: %x elr: %x spsr: %x far: %x\n", esr, elr, spsr,
           far);
    return regs;
}

struct registers* int_irq_handler(struct registers* regs) {
    u32 iar = *GICC_IAR;
    u32 irq = iar & 0x3ff;

    if (irq_handlers[irq] != 0) {
        regs = irq_handlers[irq](irq, regs);
    } else {
        printf("\nno handler for irq %d\n", irq);
        fb_flush();
    }

    *GICC_EOIR = iar;
    return regs;
}

void int_fiq_handler() {
    printf("fiq");
}

void int_serror_handler() {
    printf("serror");
}

void set_irq_handler(u32 irq, irq_handler handler) {
    if (irq > sizeof(irq_handlers) / sizeof(irq_handler)) {
        printf("\ntoo big irq number: %d", irq);
        return;
    }

    irq_handlers[irq] = handler;
}
