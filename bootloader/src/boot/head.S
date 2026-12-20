    .section .text.head

    .global _start
    .type _start@function
_start:
    b start
    nop

    // text offset
    .quad 0x80000

    // image size
    .quad __data_end - _start

    // flags
    .quad 2

    // reserved
    .quad 0, 0, 0

    // magic
    .ascii "ARM\x64"

    // reserved
    .word 0

start:
    mov x19, x0

    ldr x0, =task_stacks
    ldr x1, =CONFIG_TASK_STACK_SIZE
    add x0, x0, x1
    mov sp, x0

    ldr x0, =__bss_start
    ldr x1, =__bss_end

bss_clear:
    cmp x0, x1
    b.hs run_main

    str xzr, [x0], #8
    b bss_clear

run_main:
    ldr x1, =aboot_dtb_address
    str x19, [x1]

    bl main

    .global hang
    .type hang@function
hang:
    wfe
    b hang


    .global start_linux
    .type start_linux@function
start_linux:
    msr daifset, #15
    mov x19, x0
    mov x20, x1
    dsb sy

    mrs x0, clidr_el1                // сброс всех уровней D-кэша
    and x3, x0, #0x7000000
    lsr x3, x3, #23
    cbz x3, 5f
    mov x10, #0
1:  add x2, x10, x10, lsr #1
    lsr x1, x0, x2
    and x1, x1, #7
    cmp x1, #2
    b.lt 4f
    msr csselr_el1, x10
    isb
    mrs x1, ccsidr_el1
    and x2, x1, #7
    add x2, x2, #4                   // log2(размер строки)
    mov x4, #0x3ff
    and x4, x4, x1, lsr #3           // макс. way
    clz w5, w4
    mov x7, #0x7fff
    and x7, x7, x1, lsr #13          // макс. set
2:  mov x9, x4
3:  lsl x6, x9, x5
    lsl x12, x7, x2
    orr x11, x10, x6
    orr x11, x11, x12
    dc cisw, x11
    subs x9, x9, #1
    b.ge 3b
    subs x7, x7, #1
    b.ge 2b
4:  add x10, x10, #2
    cmp x3, x10
    b.gt 1b
5:  dsb sy
    isb

    mrs x0, sctlr_el1                // MMU и D-кэш выключить
    bic x0, x0, #(1 << 0)
    bic x0, x0, #(1 << 2)
    msr sctlr_el1, x0
    isb
    tlbi vmalle1
    ic iallu
    dsb sy
    isb

    mov x0, x20                      // x0 = dtb
    mov x1, xzr
    mov x2, xzr
    mov x3, xzr
    br  x19                          // br, не ret
