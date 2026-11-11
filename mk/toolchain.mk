CROSS_COMPILE ?= aarch64-none-elf-

CC := $(CROSS_COMPILE)gcc
AS := $(CROSS_COMPILE)gcc
LD := $(CROSS_COMPILE)ld
OBJCOPY := $(CROSS_COMPILE)objcopy

MKBOOTIMG := mkbootimg

GZIP := gzip
SED := sed
GREP := grep

CC_FLAGS += -MMD -MP -I./include -fanalyzer -fanalyzer-transitivity -Wall -Wextra
AS_FLAGS += -MMD -MP
LD_FLAGS +=

KCONFIG_CONFIG ?= .config
KCONFIG_AUTOHEADER := $(build)/generated/config.h
KCONFIG_DEPS       := $(build)/generated/include

CC_FLAGS += -include $(KCONFIG_AUTOHEADER) -I $(KCONFIG_DEPS)
AS_FLAGS += -x assembler-with-cpp -include $(KCONFIG_AUTOHEADER)

menuconfig:
	@menuconfig

$(KCONFIG_AUTOHEADER): $(KCONFIG_CONFIG)
	@mkdir -p $(dir $@)
	@mkdir -p $(KCONFIG_DEPS)
	genconfig --header-path $@ --sync-deps $(KCONFIG_DEPS)
