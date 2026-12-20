build ?= build
src ?= src

$(build)/boot.img: $(build)/bootloader-dtb
	$(MKBOOTIMG) \
		--output $@ \
		--kernel $< \
		--ramdisk ramdisk.img \
		--base 0x80000000 \
		--kernel_offset 0x80000

include ../mk/toolchain.mk
include ../mk/rules.mk

include $(KCONFIG_CONFIG)

include $(src)/Makefile

DEP := $(OBJ:%.o=%.d)

CC_FLAGS += -mgeneral-regs-only -ffreestanding -mstrict-align -mcpu=cortex-a53 -march=armv8-a -O2 -include ./include/stdint.h
LD_FLAGS += -nostdlib -gc-sections

.PHONY: $(build)/boot.img menuconfig clean

$(build)/bootloader-dtb: $(build)/bootloader.gz
	cat $< ./msm8917-xiaomi-rolex.dtb > $@

$(build)/bootloader.gz: $(build)/bootloader.bin
	$(GZIP) -9 -c $< > $@

$(build)/bootloader.bin: $(build)/bootloader.elf
	$(OBJCOPY) -O binary $< $@

$(build)/bootloader.elf: $(OBJ)
	$(LD) $(LD_FLAGS) -T linker.ld -Map=$(build)/bootloader.elf.map $^ -o $@

clean:
	rm -rf $(build)

-include $(DEP)
