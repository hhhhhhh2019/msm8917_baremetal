#include "app/menu.h"
#include "graphics/fb.h"
#include "log.h"
#include "task.h"

__attribute__((constructor)) int init_menu() {
    task_create(menu_loop, NULL);
    return 0;
}

void rect(u32 x, u32 y, u32 w, u32 h, color_t color) {
    for (u32 j = 0; j < h; j++) {
        for (u32 i = 0; i < w; i++) {
            fb_pixel_set(x + i, y + j, color);
        }
    }
}

void menu_draw() {
    rect(100, 100, 520, 40, (color_t){255, 255, 255});
    rect(100, 160, 520, 40, (color_t){255, 255, 255});
    rect(100, 220, 520, 40, (color_t){255, 255, 255});
}

void menu_loop(void*) {
    while (1) {
        menu_draw();
    }
}
