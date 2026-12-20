#include "boot/mmu.h"
#include "devices/emmc.h"
#include "devices/gic.h"
#include "devices/gpio.h"
#include "devices/spmi.h"
#include "event_queue.h"
#include "graphics/fb.h"
#include "interrupts/interrupts.h"
#include "libfdt.h"
#include "log.h"
#include "task.h"
#include "utils.h"

extern int (*__init_array_start[])(void);
extern int (*__init_array_end[])(void);

#define PON_SID  0x00
#define PON_PPID 0x08
#define PON_BASE 0x0800

// Регистры прерываний PON (стандартная карта SPMI peripheral)
#define PON_INT_RT_STS   (PON_BASE + 0x10) // текущее состояние пинов (Real-Time)
#define PON_INT_SET_TYPE (PON_BASE + 0x11) // 0 = level, 1 = edge
#define PON_INT_POL_HIGH (PON_BASE + 0x12) // 1 = rising / high
#define PON_INT_POL_LOW  (PON_BASE + 0x13) // 1 = falling / low
#define PON_INT_LATCHED_CLR                                   \
    (PON_BASE + 0x14) // запись 1 сбрасывает защёлкнутый флаг
#define PON_INT_EN_SET      (PON_BASE + 0x15) // запись 1 включает прерывание
#define PON_INT_EN_CLR      (PON_BASE + 0x16) // запись 1 выключает прерывание
#define PON_INT_LATCHED_STS (PON_BASE + 0x18) // какие прерывания сработали

#define PON_BIT_PWRKEY (1 << 0) // linux,code 0x74 (KEY_POWER)
#define PON_BIT_RESIN  (1 << 1) // linux,code 0x72 (KEY_VOLUMEDOWN)
#define PON_BTN_MASK   (PON_BIT_PWRKEY | PON_BIT_RESIN)

struct registers* tlmm_handler(u32 irq, struct registers* regs) {
    tlmm_set_status(91, 0);

    if (tlmm_get_mode(91) == 0) {
        event_send(EV_BTN_VOL_UP);
    }

    return regs;
}

static i32 pon_apid = -1;

static struct registers* pon_irq_handler(u32, struct registers* regs) {
    if (pon_apid < 0)
        return regs;

    u32 arb_sts = *PMIC_ARB_IRQ_STATUS(pon_apid);
    if (arb_sts == 0)
        return regs;

    u8 latched = 0;
    u8 rt      = 0;
    pmic_arb_read(PON_SID, PON_INT_LATCHED_STS, 1, &latched);
    pmic_arb_read(PON_SID, PON_INT_RT_STS, 1, &rt);

    u8 clr = latched & PON_BTN_MASK;
    if (clr) {
        pmic_arb_write(PON_SID, PON_INT_LATCHED_CLR, 1, &clr);
    }
    *PMIC_ARB_IRQ_CLEAR(pon_apid) = arb_sts;

    if ((latched & PON_BIT_PWRKEY) && (rt & PON_BIT_PWRKEY)) {
        event_send(EV_BTN_POWER);
    }
    if ((latched & PON_BIT_RESIN) && (rt & PON_BIT_RESIN)) {
        event_send(EV_BTN_VOL_DOWN);
    }

    return regs;
}

void pon_irq_init(void) {
    pon_apid = pmic_arb_get_apid(PON_SID, PON_PPID);
    if (pon_apid < 0) {
        printf("PON apid not found\n");
        return;
    }

    u8 val;

    val = PON_BTN_MASK;
    pmic_arb_write(PON_SID, PON_INT_EN_CLR, 1, &val);

    val = PON_BTN_MASK;
    pmic_arb_write(PON_SID, PON_INT_SET_TYPE, 1, &val);

    val = PON_BTN_MASK;
    pmic_arb_write(PON_SID, PON_INT_POL_HIGH, 1, &val);
    val = 0x00;
    pmic_arb_write(PON_SID, PON_INT_POL_LOW, 1, &val);

    val = 0xFF;
    pmic_arb_write(PON_SID, PON_INT_LATCHED_CLR, 1, &val);
    *PMIC_ARB_IRQ_CLEAR(pon_apid) = 0x1;

    val = PON_BTN_MASK;
    pmic_arb_write(PON_SID, PON_INT_EN_SET, 1, &val);

    *PMIC_ARB_IRQ_ENABLE(pon_apid) = 1;
    set_irq_handler(SPMI_IRQ, pon_irq_handler);
    gic_unmask_interrupt(SPMI_IRQ);
}

u8 pon_read_buttons(void) {
    u8 sts = 0;
    if (pmic_arb_read(PON_SID, PON_INT_RT_STS, 1, &sts) != 0)
        return 0;
    return sts & PON_BTN_MASK;
}

void main() {
    fb_draw_at((void*)0x90001000ULL);

    puts("start\n");

    set_vector_table(&vector_table);
    gic_init();

    /*
     D or bit 9 - when it’s set to 1, debug exceptions are masked;
     A or bit 8 - when it’s set to 1, SError is masked;
     I or bit 7 - when it’s set to 1, IRQs are masked;
     F or bit 6 - when it’s set to 1, FIQs are masked.
     */
    asm volatile("msr daifclr, #15" ::: "memory");

#ifdef CONFIG_MMU
    mmu_init();

    puts("mmu finished\n");
#endif

    for (u32 i = 0; i < 16; i++) {
        if (emmc_init() == 0)
            goto emmc_ready;
    }

    printf("Failed to initialize emmc\n");
    hang();

emmc_ready:

    task_system_init();

    printf("Use can use volup and voldown buttons to enable and disable "
           "flashlight\n");
    printf("Use power button to start linux once it's ready\n");

    for (int (**foo)(void) = __init_array_start; foo < __init_array_end;
         foo++) {
        if ((*foo)())
            hang();
    }
    pmic_arb_init();

    tlmm_cfg(91, GPIO_PULL_UP, GPIO_FUNC_GPIO, GPIO_2MA, GPIO_INPUT);
    tlmm_int_cfg(91, true, GPIO_ACTIVE_LOW, GPIO_DETECT_DEDGE, true, 4);

    gic_unmask_interrupt(240);
    set_irq_handler(240, &tlmm_handler);

    pon_irq_init();

    // go idle
    while (1) {
        asm volatile("wfi");
    }
}
