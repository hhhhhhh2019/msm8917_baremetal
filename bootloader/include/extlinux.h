#ifndef EXTLINUX_H_
#define EXTLINUX_H_

#define MAX_LABELS 16

struct boot_entry {
    const char* label;
    const char* menu_label;
    const char* kernel;
    const char* initrd;
    const char* fdt;
    const char* fdtdir;
    const char* overlays;
    const char* append;
};

struct extlinux_cfg {
    const char* default_label;
    unsigned int timeout_ds; /* в десятых долях секунды (как в syslinux) */
    int prompt;
    struct boot_entry entries[MAX_LABELS];
    size_t count;
};

void parse_extlinux(char* buf, struct extlinux_cfg* cfg);

#endif
