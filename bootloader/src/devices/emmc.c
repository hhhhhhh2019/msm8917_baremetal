#include "devices/emmc.h"
#include "log.h"
#include "utils.h"

// TODO: сделать клоки отдельным модулем
#define RCG_CMD (*(volatile u32*)0x1842004)
#define RCG_CFG (*(volatile u32*)0x1842008)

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

int emmc_init() {
    *EMMC_HC_SOFTWARE_RESET = 0x01;
    for (int i = 0; (*EMMC_HC_SOFTWARE_RESET & 1) && i < 1000; i++)
        delay_us(10);
    *EMMC_HC_VENDOR_SPEC = 0xA9C | (1 << 15) | (1 << 16);
    *EMMC_CORE_HC_MODE   = 1;
    *EMMC_CORE_HC_MODE |= (1 << 13);

    RCG_CFG = 0;
    RCG_CMD |= 1;
    for (int i = 0; (RCG_CMD & 1) && i < 1000; i++)
        delay_us(10);

    *EMMC_HC_CLOCK_CONTROL = 0;
    *EMMC_HC_HOST_CONTROL  = 0;
    *EMMC_HC_HOST_CONTROL2 = 0;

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
    for (u32 i = 0; !(*EMMC_HC_CLOCK_CONTROL & 2) && i < 1000; i++)
        delay_us(10);
    if (!(*EMMC_HC_CLOCK_CONTROL & 2)) {
        printf("clk not stable\n");
        return -1;
    }
    *EMMC_HC_CLOCK_CONTROL |= 0x4;
    delay_us(2000);

    u32 r;
    sd_cmd(0x0000, 0, 0, NULL);
    for (int i = 0; i < 100; i++) {
        if (!sd_cmd(0x0102, 0x40FF8080, 0, &r) && (r & 0x80000000))
            break;
        delay_us(10000);
    }
    sd_cmd(0x0209, 0, 0, NULL);
    sd_cmd(0x031A, 1 << 16, 0, NULL);
    sd_cmd(0x071B, 1 << 16, 0, NULL);
    sd_cmd(0x061B, 0x03B70200, 0, NULL);
    *EMMC_HC_HOST_CONTROL |= 0x20;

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

int sd_read(u32 lba, u32 count, u32* buf) {
    *EMMC_HC_BLOCK_SIZE  = 512;
    *EMMC_HC_BLOCK_COUNT = count;
    if (sd_cmd(0x113A, lba, 0x10, NULL))
        return -1;
    u32 s;
    if (wait_int(0x20, &s)) {
        printf("data err int=%x\n", s);
        sd_reset_lines();
        return -2;
    }
    for (u32 i = 0; i < count * 128; i++)
        buf[i] = *EMMC_HC_BUFFER;
    if (wait_int(0x2, &s)) {
        printf("xfer err int=%x\n", s);
        sd_reset_lines();
        return -3;
    }
    *EMMC_HC_INT_STATUS = -1;
    return 0;
}
