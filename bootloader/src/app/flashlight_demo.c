#include "app/flashlight_demo.h"
#include "devices/flashlight.h"
#include "log.h"
#include "task.h"

__attribute__((constructor)) int init_flashlight_demo() {
    flashlight_init();
    task_create(flashlight_demo_loop, NULL);
    printf("flashlight enabled\n");
    return 0;
}

void flashlight_demo_loop(void*) {
    bool enable = true;

    while (1) {
        flashlight_set(enable);
        enable = !enable;
        task_sleep_ms(1000);
    }
}
