#include "boot/mmu.h"
#include "devices/emmc.h"
#include "devices/gic.h"
#include "devices/qtimer.h"
#include "graphics/fb.h"
#include "interrupts/interrupts.h"
#include "log.h"
#include "task.h"
#include "utils.h"

extern void (*__init_array_start[])(void);
extern void (*__init_array_end[])(void);

struct registers* timer_handler(u32, struct registers* regs) {
    start_timer(100);
    return task_switch(regs);
}

static int wait_int(u32 mask, u32* out) {
    for (u32 i = 0; i < 2000000; i++) {
        u32 s = *EMMC_HC_INT_STATUS;
        if (s & (mask | 0x8000)) {
            *out = s;
            return (s & 0x8000) ? -1 : 0;
        }
    }
    *out = *EMMC_HC_INT_STATUS;
    return -2;
}

static void sd_reset_lines(void) {
    *EMMC_HC_SOFTWARE_RESET = 0x06;
    while (*EMMC_HC_SOFTWARE_RESET & 0x06)
        ;
}

static int cmd_noresp(void) {
    *EMMC_HC_INT_STATUS    = 0xFFFFFFFF;
    *EMMC_HC_ARGUMENT      = 0;
    *EMMC_HC_TRANSFER_MODE = 0;
    *EMMC_HC_COMMAND       = 0x0400; // CMD4, без ответа
    u32 s;
    int r = wait_int(0x1, &s);
    printf("cmd4: r=%d int=%x pstate=%x\n", r, s, *EMMC_HC_PRESENT_STATE);
    sd_reset_lines();
    return r;
}

static int pwrctl_ack(void) {
    u32 st = *EMMC_CORE_PWRCTL_STATUS & 0xF;
    printf("pwr: st=%x mask=%x ctl=%x\n", st, *EMMC_CORE_PWRCTL_MASK,
           *EMMC_CORE_PWRCTL_CTL);
    if (!st)
        return 0; // подтверждать нечего

    *EMMC_CORE_PWRCTL_CLEAR = st;
    int tries               = 0;
    while ((*EMMC_CORE_PWRCTL_STATUS & st) && tries < 10) {
        for (volatile u32 i = 0; i < 100000; i++)
            ;
        /* delay_us(10); */
        *EMMC_CORE_PWRCTL_CLEAR = st;
        tries++;
    }
    printf("pwr: after clear st=%x tries=%d\n", *EMMC_CORE_PWRCTL_STATUS & 0xF,
           tries);

    // как Linux для BUS_ON: BUS_SUCCESS | IO_SUCCESS
    u32 ack = 0;
    if (st & 0x2)
        ack |= 0x1 | 0x4; // BUS_ON  -> bus success + io success
    if (st & 0x1)
        ack |= 0x1; // BUS_OFF -> bus success
    if (st & 0xC)
        ack |= 0x4; // IO_LOW/HIGH -> io success
    *EMMC_CORE_PWRCTL_CTL = ack;

    for (volatile u32 i = 0; i < 1000000; i++)
        ;
    /* delay_us(100); */
    printf("pwr: after ack st=%x ctl=%x\n", *EMMC_CORE_PWRCTL_STATUS & 0xF,
           *EMMC_CORE_PWRCTL_CTL);
    return 0;
}

int sd_cmd(u32 cmd, u32 arg, u32 mode, u32* resp) {
    for (u32 i = 0; (*EMMC_HC_PRESENT_STATE & 3) && i < 2000000; i++)
        ;
    if (*EMMC_HC_PRESENT_STATE & 3)
        return -3;
    *EMMC_HC_INT_STATUS    = -1;
    *EMMC_HC_ARGUMENT      = arg;
    *EMMC_HC_TRANSFER_MODE = mode;
    *EMMC_HC_COMMAND       = cmd;

    asm volatile("dsb sy" ::: "memory");
    for (volatile int i = 0; i < 1000; i++)
        ;
    printf("after cmd: pstate=%x int=%x inten=%x\n", *EMMC_HC_PRESENT_STATE,
           *EMMC_HC_INT_STATUS, *EMMC_HC_INT_ENABLE);
    printf("rb: arg=%x mode=%x cmd=%x tmo=%x clk=%x hc2=%x\n",
           *EMMC_HC_ARGUMENT, *EMMC_HC_TRANSFER_MODE, *EMMC_HC_COMMAND,
           *EMMC_HC_TIMEOUT_CONTROL, *EMMC_HC_CLOCK_CONTROL,
           *EMMC_HC_HOST_CONTROL2);

    u32 s;
    int r = wait_int(0x1, &s);
    if ((cmd & 3) == 3) {
        u32 s2;
        if (wait_int(0x2, &s2)) {
            sd_reset_lines();
            return -4;
        }
    }
    if (r) {
        printf("cmd err %d int=%x\n", r, s);
        sd_reset_lines();
        return r;
    }
    if (resp)
        *resp = *EMMC_HC_RESPONSE;
    *EMMC_HC_INT_STATUS = 1;
    return 0;
}

int sd_read(u32 lba, u32* buf) {
    *EMMC_HC_BLOCK_SIZE  = 512;
    *EMMC_HC_BLOCK_COUNT = 1;
    if (sd_cmd(0x113A, lba, 0x10, NULL))
        return -1;
    u32 s;
    if (wait_int(0x20, &s)) {
        printf("data err int=%x\n", s);
        sd_reset_lines();
        return -2;
    }
    for (int i = 0; i < 128; i++)
        buf[i] = *EMMC_HC_BUFFER;
    if (wait_int(0x2, &s)) {
        printf("xfer err int=%x\n", s);
        sd_reset_lines();
        return -3;
    }
    *EMMC_HC_INT_STATUS = -1;
    return 0;
}

#define RCG_CMD (*(volatile u32*)0x1842004)
#define RCG_CFG (*(volatile u32*)0x1842008)

int emmc_host_init(void) {
    printf("vs=%x dllcfg=%x dllsts=%x\n", *EMMC_HC_VENDOR_SPEC,
           *EMMC_HC_DLL_CONFIG, *EMMC_HC_DLL_STATUS);

    // сброс контроллера и Qualcomm-обвязка (как probe в sdhci-msm.c)
    *EMMC_HC_SOFTWARE_RESET = 0x01;
    for (int i = 0; (*EMMC_HC_SOFTWARE_RESET & 1) && i < 1000; i++)
        delay_us(10);
    *EMMC_HC_VENDOR_SPEC =
        0xA9C | (1 << 15) | (1 << 16); // POR + IO_PAD_PWR_SWITCH(_EN) для 1.8 В
    *EMMC_CORE_HC_MODE = 1;            // HC_MODE_EN
    *EMMC_CORE_HC_MODE |= (1 << 13);   // FF_CLK_SW_RST_DIS

    // клок RCG -> XO, без деления
    RCG_CFG = 0;
    RCG_CMD |= 1; // UPDATE
    for (int i = 0; (RCG_CMD & 1) && i < 1000; i++)
        delay_us(10);

    *EMMC_HC_CLOCK_CONTROL = 0;
    *EMMC_HC_HOST_CONTROL  = 0; // 1 бит
    *EMMC_HC_HOST_CONTROL2 = 0; // legacy

    // питание 1.8 В + подтверждение PWRCTL (с ограничением по времени)
    *EMMC_HC_POWER_CONTROL = 0x0B;
    for (int i = 0; i < 1000; i++) {
        u32 st = *EMMC_CORE_PWRCTL_STATUS & 0xF;
        if (!st) {
            delay_us(10);
            continue;
        }
        *EMMC_CORE_PWRCTL_CLEAR = st;
        delay_us(10);
        u32 ack = 0;
        if (st & 0x2)
            ack |= 0x1 | 0x4;
        if (st & 0x1)
            ack |= 0x1;
        if (st & 0xC)
            ack |= 0x4;
        *EMMC_CORE_PWRCTL_CTL = ack;
        break;
    }

    *EMMC_HC_TIMEOUT_CONTROL = 0x0E;
    *EMMC_HC_SIGNAL_ENABLE   = 0;
    *EMMC_HC_INT_ENABLE      = 0x03FF0033;

    // 19.2 МГц / (2*24) = 400 кГц
    *EMMC_HC_CLOCK_CONTROL = (24 << 8) | 0x1;
    for (int i = 0; !(*EMMC_HC_CLOCK_CONTROL & 2) && i < 1000; i++)
        delay_us(10);
    if (!(*EMMC_HC_CLOCK_CONTROL & 2)) {
        printf("clk not stable\n");
        return -1;
    }
    *EMMC_HC_CLOCK_CONTROL |= 0x4;
    delay_us(2000);
    return 0;
}

void main() {
    // раскомментировать, если текст не выводится
    // TODO: починить bss либо поянть, почему caret сам не обнуляется
    /* caret_move(0, 0); */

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

    /* task_system_init(); */

    /* for (void (**foo)(void) = __init_array_start; foo < __init_array_end;
     * foo++) { */
    /*     (*foo)(); */
    /* } */

    /* gic_unmask_interrupt(QTIMER_IRQ); */
    /* set_irq_handler(QTIMER_IRQ, &timer_handler); */

    /* start_timer(100); */

    printf("Present state: %x\n", *EMMC_HC_PRESENT_STATE);
    printf("Host control: %x\n", *EMMC_HC_HOST_CONTROL);
    printf("Host control2: %x\n", *EMMC_HC_HOST_CONTROL2);
    printf("Power control: %x\n", *EMMC_HC_POWER_CONTROL);
    printf("Clock control: %x\n", *EMMC_HC_CLOCK_CONTROL);
    printf("CAPS: %x\n", *EMMC_HC_CAPABILITIES);
    printf("CAPS1: %x\n", *EMMC_HC_CAPABILITIES_1);

    printf("MCI version: %x\n", *EMMC_CORE_MCI_VERSION);
    printf("HC mode: %x\n", *EMMC_CORE_HC_MODE);
    printf("PWCTRL status: %x\n", *EMMC_CORE_PWRCTL_STATUS);
    printf("vendor spec: %x\n", *EMMC_HC_VENDOR_SPEC);

    u8 buf[512];

    u32 r;
    emmc_host_init();
    sd_cmd(0x0000, 0, 0, NULL);     // CMD0
    for (int i = 0; i < 100; i++) { // CMD1, ждать бит 31
        if (!sd_cmd(0x0102, 0x40FF8080, 0, &r) && (r & 0x80000000))
            break;
        delay_us(10000);
    }
    printf("ocr=%x\n", r);
    sd_cmd(0x0209, 0, 0, NULL);          // CMD2
    sd_cmd(0x031A, 1 << 16, 0, NULL);    // CMD3, RCA=1
    sd_cmd(0x071B, 1 << 16, 0, NULL);    // CMD7, выбрать карту
    sd_cmd(0x061B, 0x03B70200, 0, NULL); // CMD6: BUS_WIDTH = 8 бит
    *EMMC_HC_HOST_CONTROL |= 0x20;       // и на стороне хоста
    sd_read(1, (u32*)buf);               // GPT

    for (u32 i = 0; i < 512; i += 16) {
        printf("%02x ", buf[i + 0]);
        printf("%02x ", buf[i + 1]);
        printf("%02x ", buf[i + 2]);
        printf("%02x ", buf[i + 3]);
        printf("%02x ", buf[i + 4]);
        printf("%02x ", buf[i + 5]);
        printf("%02x ", buf[i + 6]);
        printf("%02x ", buf[i + 7]);
        printf("%02x ", buf[i + 8]);
        printf("%02x ", buf[i + 9]);
        printf("%02x ", buf[i + 10]);
        printf("%02x ", buf[i + 11]);
        printf("%02x ", buf[i + 12]);
        printf("%02x ", buf[i + 13]);
        printf("%02x ", buf[i + 14]);
        printf("%02x\n", buf[i + 15]);
    }

    hang();
}
