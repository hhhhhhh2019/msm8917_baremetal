#ifndef _EMMC_H
#define _EMMC_H

#define EMMC_HC_BASE   0x7824900ULL // 0x7864900 - slot 2
#define EMMC_CORE_BASE 0x7824000ULL // 0x7864000 - slot 2

#define EMMC_CORE_POWER            ((volatile u32*)(EMMC_CORE_BASE + 0x00))
#define EMMC_CORE_MCI_DATA_CNT     ((volatile u32*)(EMMC_CORE_BASE + 0x30))
#define EMMC_CORE_MCI_STATUS       ((volatile u32*)(EMMC_CORE_BASE + 0x34))
#define EMMC_CORE_MCI_FIFO_CNT     ((volatile u32*)(EMMC_CORE_BASE + 0x44))
#define EMMC_CORE_MCI_VERSION      ((volatile u32*)(EMMC_CORE_BASE + 0x50))
#define EMMC_CORE_GENERICS         ((volatile u32*)(EMMC_CORE_BASE + 0x70))
#define EMMC_CORE_HC_MODE          ((volatile u32*)(EMMC_CORE_BASE + 0x78))
#define EMMC_CORE_TESTBUS_CONFIG   ((volatile u32*)(EMMC_CORE_BASE + 0xCC))
#define EMMC_CORE_PWRCTL_STATUS    ((volatile u32*)(EMMC_CORE_BASE + 0xDC))
#define EMMC_CORE_PWRCTL_MASK      ((volatile u32*)(EMMC_CORE_BASE + 0xE0))
#define EMMC_CORE_PWRCTL_CLEAR     ((volatile u32*)(EMMC_CORE_BASE + 0xE4))
#define EMMC_CORE_PWRCTL_CTL       ((volatile u32*)(EMMC_CORE_BASE + 0xE8))
#define EMMC_CORE_SDCC_DEBUG_REG   ((volatile u32*)(EMMC_CORE_BASE + 0x124))
#define EMMC_CORE_TESTBUS_SEL2_BIT 4
#define EMMC_CORE_TESTBUS_ENA      (1 << 3)
#define EMMC_CORE_TESTBUS_SEL2     (1 << 4)

#define EMMC_HC_DMA_ADDRESS      ((volatile u32*)(EMMC_HC_BASE + 0x00))
#define EMMC_HC_BLOCK_SIZE       ((volatile u16*)(EMMC_HC_BASE + 0x04))
#define EMMC_HC_BLOCK_COUNT      ((volatile u16*)(EMMC_HC_BASE + 0x06))
#define EMMC_HC_ARGUMENT         ((volatile u32*)(EMMC_HC_BASE + 0x08))
#define EMMC_HC_TRANSFER_MODE    ((volatile u16*)(EMMC_HC_BASE + 0x0C))
#define EMMC_HC_COMMAND          ((volatile u16*)(EMMC_HC_BASE + 0x0E))
#define EMMC_HC_RESPONSE         ((volatile u32*)(EMMC_HC_BASE + 0x10)) /* 4 слова */
#define EMMC_HC_BUFFER           ((volatile u32*)(EMMC_HC_BASE + 0x20))
#define EMMC_HC_PRESENT_STATE    ((volatile u32*)(EMMC_HC_BASE + 0x24))
#define EMMC_HC_HOST_CONTROL     ((volatile u8*)(EMMC_HC_BASE + 0x28))
#define EMMC_HC_POWER_CONTROL    ((volatile u8*)(EMMC_HC_BASE + 0x29))
#define EMMC_HC_CLOCK_CONTROL    ((volatile u16*)(EMMC_HC_BASE + 0x2C))
#define EMMC_HC_TIMEOUT_CONTROL  ((volatile u8*)(EMMC_HC_BASE + 0x2E))
#define EMMC_HC_SOFTWARE_RESET   ((volatile u8*)(EMMC_HC_BASE + 0x2F))
#define EMMC_HC_INT_STATUS       ((volatile u32*)(EMMC_HC_BASE + 0x30))
#define EMMC_HC_INT_ENABLE       ((volatile u32*)(EMMC_HC_BASE + 0x34))
#define EMMC_HC_SIGNAL_ENABLE    ((volatile u32*)(EMMC_HC_BASE + 0x38))
#define EMMC_HC_AUTO_CMD_STATUS  ((volatile u16*)(EMMC_HC_BASE + 0x3C))
#define EMMC_HC_HOST_CONTROL2    ((volatile u16*)(EMMC_HC_BASE + 0x3E))
#define EMMC_HC_CAPABILITIES     ((volatile u32*)(EMMC_HC_BASE + 0x40))
#define EMMC_HC_CAPABILITIES_1   ((volatile u32*)(EMMC_HC_BASE + 0x44))
#define EMMC_HC_MAX_CURRENT      ((volatile u32*)(EMMC_HC_BASE + 0x48))
#define EMMC_HC_MAX_CURRENT_1    ((volatile u32*)(EMMC_HC_BASE + 0x4C))
#define EMMC_HC_SET_ACMD12_ERROR ((volatile u16*)(EMMC_HC_BASE + 0x50))
#define EMMC_HC_SET_INT_ERROR    ((volatile u16*)(EMMC_HC_BASE + 0x52))
#define EMMC_HC_ADMA_ERROR       ((volatile u32*)(EMMC_HC_BASE + 0x54))
#define EMMC_HC_ADMA_ADDRESS     ((volatile u32*)(EMMC_HC_BASE + 0x58))
#define EMMC_HC_ADMA_ADDRESS_HI  ((volatile u32*)(EMMC_HC_BASE + 0x5C))
#define EMMC_HC_SLOT_INT_STATUS  ((volatile u16*)(EMMC_HC_BASE + 0xFC))
#define EMMC_HC_HOST_VERSION     ((volatile u16*)(EMMC_HC_BASE + 0xFE))

#define EMMC_HC_DLL_CONFIG        ((volatile u32*)(EMMC_HC_BASE + 0x100))
#define EMMC_HC_DLL_STATUS        ((volatile u32*)(EMMC_HC_BASE + 0x108))
#define EMMC_HC_VENDOR_SPEC       ((volatile u32*)(EMMC_HC_BASE + 0x10C))
#define EMMC_HC_VENDOR_SPEC_FUNC2 ((volatile u32*)(EMMC_HC_BASE + 0x110))
#define EMMC_HC_VENDOR_SPEC_ADMA_ERR_ADDR0  \
    ((volatile u32*)(EMMC_HC_BASE + 0x114))
#define EMMC_HC_VENDOR_SPEC_ADMA_ERR_ADDR1  \
    ((volatile u32*)(EMMC_HC_BASE + 0x118))
#define EMMC_HC_VENDOR_SPEC_CAPABILITIES0   \
    ((volatile u32*)(EMMC_HC_BASE + 0x11C))
#define EMMC_HC_DDR_200_CFG    ((volatile u32*)(EMMC_HC_BASE + 0x184))
#define EMMC_HC_VENDOR_SPEC3   ((volatile u32*)(EMMC_HC_BASE + 0x1B0))
#define EMMC_HC_DLL_CONFIG_2   ((volatile u32*)(EMMC_HC_BASE + 0x1B4))
#define EMMC_HC_DDR_CONFIG_OLD ((volatile u32*)(EMMC_HC_BASE + 0x1B8))
#define EMMC_HC_DDR_CONFIG     ((volatile u32*)(EMMC_HC_BASE + 0x1BC))

int emmc_init();
int sd_cmd(u32 cmd, u32 arg, u32 mode, u32* resp);
int sd_read(u32 lba, u32 count, u32* buf);

#endif // _EMMC_H
