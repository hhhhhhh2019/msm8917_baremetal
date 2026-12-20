#include "extlinux.h"

static int is_space(char c) {
    return c == ' ' || c == '\t';
}

static char to_lower(char c) {
    return (c >= 'A' && c <= 'Z') ? (char)(c + ('a' - 'A')) : c;
}

/* Проверяет, начинается ли строка s с ключевого слова kw (без учёта регистра),
 * после которого идёт пробел/таб или конец строки. Если да — возвращает
 * указатель на начало значения (после пробелов). */
static char* match_kw(char* s, const char* kw) {
    while (*kw) {
        if (to_lower(*s) != to_lower(*kw))
            return NULL;
        s++;
        kw++;
    }
    if (*s != '\0' && !is_space(*s))
        return NULL;
    while (is_space(*s))
        s++;
    return s;
}

static void rtrim(char* s) {
    size_t n = 0;
    while (s[n] != '\0')
        n++;
    while (n > 0 && is_space(s[n - 1]))
        s[--n] = '\0';
}

static unsigned int parse_uint(const char* s) {
    unsigned int v = 0;
    while (*s >= '0' && *s <= '9') {
        v = v * 10u + (unsigned int)(*s - '0');
        s++;
    }
    return v;
}

void parse_extlinux(char* buf, struct extlinux_cfg* cfg) {
    cfg->default_label = NULL;
    cfg->timeout_ds    = 0;
    cfg->prompt        = 0;
    cfg->count         = 0;

    struct boot_entry* cur = NULL;
    char* p                = buf;

    while (*p != '\0') {
        char* line = p;
        while (*p != '\0' && *p != '\n' && *p != '\r')
            p++;
        if (*p != '\0') {
            *p++ = '\0';
            if (*p == '\n')
                p++;
        }

        while (is_space(*line))
            line++;
        rtrim(line);

        if (*line == '\0' || *line == '#')
            continue;

        char* val;
        if ((val = match_kw(line, "LABEL")) != NULL) {
            if (cfg->count >= MAX_LABELS) {
                cur = NULL;
                continue;
            }
            cur        = &cfg->entries[cfg->count++];
            *cur       = (struct boot_entry){0};
            cur->label = val;
            continue;
        }

        if (cur == NULL) {
            if ((val = match_kw(line, "DEFAULT")) != NULL)
                cfg->default_label = val;
            else if ((val = match_kw(line, "TIMEOUT")) != NULL)
                cfg->timeout_ds = parse_uint(val);
            else if ((val = match_kw(line, "PROMPT")) != NULL)
                cfg->prompt = (int)parse_uint(val);
        } else {
            if ((val = match_kw(line, "MENU LABEL")) != NULL)
                cur->menu_label = val;
            else if ((val = match_kw(line, "KERNEL")) != NULL
                     || (val = match_kw(line, "LINUX")) != NULL)
                cur->kernel = val;
            else if ((val = match_kw(line, "INITRD")) != NULL)
                cur->initrd = val;
            else if ((val = match_kw(line, "FDT")) != NULL)
                cur->fdt = val;
            else if ((val = match_kw(line, "FDTDIR")) != NULL)
                cur->fdtdir = val;
            else if ((val = match_kw(line, "FDTOVERLAYS")) != NULL)
                cur->overlays = val;
            else if ((val = match_kw(line, "APPEND")) != NULL)
                cur->append = val;
        }
    }
}
