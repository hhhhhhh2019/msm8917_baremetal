#include "task.h"
#include "app/menu.h"
#include "log.h"

__attribute__((constructor))
void init_menu() {
    task_create(menu_loop, NULL);
}

void menu_loop(void*) {
    while (1) {
        putc('m');
    }
}
