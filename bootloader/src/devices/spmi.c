#include "devices/spmi.h"

// TODO: есть вероятность, что оно не работает

static i16 channels[1 << 12]; // 8 + 4 бит

void pmic_arb_init() {
    /* u32 arb_ver = *SPMI_CORE; */

    /* printf("arb_ver: %x\n", arb_ver); */

    for (u32 i = 0; i < sizeof(channels) / sizeof(channels[0]); i++) {
        channels[i] = -1;
    }

    for (u32 i = 0; i < 256; i++) {
        u32 reg = *PMIC_ARB_REG_CHNL(i);

        if (reg == 0)
            continue;

        u8 slave_id     = (reg >> 16) & 0xf;
        u8 ppid_address = (reg >> 8) & 0xff;

        channels[CHNL_IDX(slave_id, ppid_address)] = i;

        /* fb_put_str("    "); */
        /* fb_put_hex(i, 2); */
        /* fb_put_str(": "); */
        /* /\* fb_put_hex(reg, 6); *\/ */
        /* fb_put_hex(slave_id, 1); */
        /* fb_put_char(' '); */
        /* fb_put_hex(ppid_address, 2); */
        /* if (i % 6 == 5) { */
        /*     fb_put_char('\n'); */
        /* } else { */
        /*     fb_put_str("  "); */
        /* } */
    }
}

static void pmic_arb_write_wdata(u8 chnl, u8 reg, u8 count, const u8* data) {
    u32 val = 0;
    for (u8 i = 0; i < count; i++) {
        val |= ((u32)data[i]) << (i * 8);
    }
    *PMIC_ARB_CHNLn_WDATA(chnl, reg) = val;
}

static void pmic_arb_read_rdata(u8 chnl, u8 reg, u8 count, u8* data) {
    u32 val = *PMIC_ARB_CHNLn_RDATA(chnl, reg);
    for (u8 i = 0; i < count; i++) {
        data[i] = (val >> (i * 8)) & 0xff;
    }
}

static i32 pmic_arb_wait_done(i32 apid) {
    u32 timeout = 1000000;
    u32 val;
    do {
        val = *PMIC_ARB_CHNLn_STATUS(apid);
        if (val & PMIC_ARB_STATUS_DONE) {
            return (i32)(val ^ PMIC_ARB_STATUS_DONE); // 0 если без ошибок
        }
    } while (--timeout > 0);
    return -2; // timeout
}

i32 pmic_arb_write(u8 sid, u16 addr, u8 len, const u8* data) {
    if (len == 0 || len > 8 || !data)
        return -3;

    u8 ppid   = (addr >> 8) & 0xff;
    u8 offset = addr & 0xff;

    i32 apid = channels[CHNL_IDX(sid, ppid)];
    if (apid == -1)
        return -1;

    // 1. Сначала кладём данные в WDATA0 / WDATA1
    for (u8 i = 0; i < len; i += 4) {
        u8 chunk = (len - i > 4) ? 4 : (len - i);
        pmic_arb_write_wdata(apid, i / 4, chunk, data + i);
    }

    // 2. Потом отправляем команду
    u32 cmd = ((u32)PMIC_ARB_OP_EXT_WRITEL << PMIC_ARB_CMD_OPCODE_SHIFT)
            | ((u32)0 << PMIC_ARB_CMD_PRIORITY_SHIFT)
            | ((u32)offset << PMIC_ARB_CMD_ADDR_OFFSET_SHIFT)
            | ((u32)(len - 1) << PMIC_ARB_CMD_BYTE_CNT_SHIFT);

    *PMIC_ARB_CHNLn_CMD(apid) = cmd;

    return pmic_arb_wait_done(apid);
}

i32 pmic_arb_read(u8 sid, u16 addr, u8 len, u8* data) {
    if (len == 0 || len > 8 || !data)
        return -3;

    u8 ppid   = (addr >> 8) & 0xff;
    u8 offset = addr & 0xff;

    i32 apid = channels[CHNL_IDX(sid, ppid)];
    if (apid == -1)
        return -1;

    u32 cmd = ((u32)PMIC_ARB_OP_EXT_READL << PMIC_ARB_CMD_OPCODE_SHIFT)
            | ((u32)0 << PMIC_ARB_CMD_PRIORITY_SHIFT)
            | ((u32)offset << PMIC_ARB_CMD_ADDR_OFFSET_SHIFT)
            | ((u32)(len - 1) << PMIC_ARB_CMD_BYTE_CNT_SHIFT);

    *PMIC_ARB_CHNLn_CMD(apid) = cmd;

    i32 err = pmic_arb_wait_done(apid);
    if (err != 0)
        return err;

    for (u8 i = 0; i < len; i += 4) {
        u8 chunk = (len - i > 4) ? 4 : (len - i);
        pmic_arb_read_rdata(apid, i / 4, chunk, data + i);
    }

    return 0;
}
