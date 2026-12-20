.section .text

.global set_vbar
.type set_vbar@function
set_vbar:
    msr VBAR_EL1, x0
    isb
    ret

.global get_vbar
.type set_vbar@function
get_vbar:
    mrs x0, VBAR_EL1
    ret

    .global sync_handler
    .global irq_handler
    .global fiq_handler
    .global serror_handler
    .global unimplemented_sync_handler
    .global unimplemented_irq_handler
    .global unimplemented_fiq_handler
    .global unimplemented_serror_handler

.macro int_enter
    sub sp, sp, #16 * 17
    stp  x0,  x1, [sp, #16 * 0]
    stp  x2,  x3, [sp, #16 * 1]
    stp  x4,  x5, [sp, #16 * 2]
    stp  x6,  x7, [sp, #16 * 3]
    stp  x8,  x9, [sp, #16 * 4]
    stp x10, x11, [sp, #16 * 5]
    stp x12, x13, [sp, #16 * 6]
    stp x14, x15, [sp, #16 * 7]
    stp x16, x17, [sp, #16 * 8]
    stp x18, x19, [sp, #16 * 9]
    stp x20, x21, [sp, #16 * 10]
    stp x22, x23, [sp, #16 * 11]
    stp x24, x25, [sp, #16 * 12]
    stp x26, x27, [sp, #16 * 13]
    stp x28, x29, [sp, #16 * 14]
    add x0, sp, #16 * 17
    stp x30, x0,  [sp, #16 * 15]

    mrs x0, elr_el1
    mrs x1, spsr_el1
    stp x0, x1, [sp, #16 * 16]
.endm

.macro int_exit
    ldp x0, x1, [sp, #16 * 16]
    msr elr_el1, x0
    msr spsr_el1, x1

    ldp  x0,  x1, [sp, #16 * 0]
    ldp  x2,  x3, [sp, #16 * 1]
    ldp  x4,  x5, [sp, #16 * 2]
    ldp  x6,  x7, [sp, #16 * 3]
    ldp  x8,  x9, [sp, #16 * 4]
    ldp x10, x11, [sp, #16 * 5]
    ldp x12, x13, [sp, #16 * 6]
    ldp x14, x15, [sp, #16 * 7]
    ldp x16, x17, [sp, #16 * 8]
    ldp x18, x19, [sp, #16 * 9]
    ldp x20, x21, [sp, #16 * 10]
    ldp x22, x23, [sp, #16 * 11]
    ldp x24, x25, [sp, #16 * 12]
    ldp x26, x27, [sp, #16 * 13]
    ldp x28, x29, [sp, #16 * 14]
    ldr x30,      [sp, #16 * 15]
    add sp, sp, #16 * 17

    eret
.endm

sync_handler:
    int_enter

    mov x0, sp
    mrs x1, esr_el1
    mrs x2, elr_el1
    mrs x3, spsr_el1
    mrs x4, far_el1
    bl int_sync_handler
    mov sp, x0

    int_exit

irq_handler:
    int_enter

    mov x0, sp
    bl int_irq_handler
    mov sp, x0

    int_exit

fiq_handler:
    int_enter

    bl int_fiq_handler

    int_exit

serror_handler:
    int_enter

    bl int_serror_handler

    int_exit

unimplemented_sync_handler:
    ldr x0, =unimplemented_sync
    bl puts
    bl fb_flush
    b hang

unimplemented_irq_handler:
    ldr x0, =unimplemented_irq
    bl puts
    bl fb_flush
    b hang

unimplemented_fiq_handler:
    ldr x0, =unimplemented_fiq
    bl puts
    bl fb_flush
    b hang

unimplemented_serror_handler:
    ldr x0, =unimplemented_serror
    bl puts
    bl fb_flush
    b hang

.global vector_table
.balign 2048
vector_table:
    // sync, irq, fiq, serror

    // Current EL with SP0
    .org vector_table + 0x000; b unimplemented_sync_handler
    .org vector_table + 0x080; b unimplemented_irq_handler
    .org vector_table + 0x100; b unimplemented_fiq_handler
    .org vector_table + 0x180; b unimplemented_serror_handler

    // Current EL with SPx (Kernel Modes)
    .org vector_table + 0x200; b sync_handler                  // in-kernel errors
    .org vector_table + 0x280; b irq_handler                   // interrupts when in kernel
    .org vector_table + 0x300; b fiq_handler
    .org vector_table + 0x380; b serror_handler

    // Lower EL (User Mode)
    .org vector_table + 0x400; b unimplemented_sync_handler    // syscall and userspace exceptions
    .org vector_table + 0x480; b unimplemented_irq_handler     // interrupts when in userspace
    .org vector_table + 0x500; b unimplemented_fiq_handler
    .org vector_table + 0x580; b unimplemented_serror_handler

    // AArch32
    .org vector_table + 0x600; b unimplemented_sync_handler
    .org vector_table + 0x680; b unimplemented_irq_handler
    .org vector_table + 0x700; b unimplemented_fiq_handler
    .org vector_table + 0x780; b unimplemented_serror_handler

.section .rodata
unimplemented_sync:
    .asciz "unimplemented sync exception"
unimplemented_irq:
    .asciz "unimplemented irq"
unimplemented_fiq:
    .asciz "unimplemented fiq"
unimplemented_serror:
    .asciz "unimplemented serror exception"
