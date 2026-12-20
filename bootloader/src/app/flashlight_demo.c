#include "app/flashlight_demo.h"
#include "devices/flashlight.h"
#include "event_queue.h"
#include "log.h"
#include "task.h"

__attribute__((constructor)) int init_flashlight_demo() {
    flashlight_init();
    printf("some delay. idk\n");
    task_create(flashlight_demo_loop, NULL);
    return 0;
}

void flashlight_demo_loop(void*) {
    event_subscribe(EV_BTN_VOL_DOWN | EV_BTN_VOL_UP);

    bool enable = false;

    while (1) {
        event_t event = event_wait();
        if (event == EV_BTN_VOL_DOWN)
            enable = false;
        if (event == EV_BTN_VOL_UP)
            enable = true;
        flashlight_set(enable);
    }
}
