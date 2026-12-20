#include "devices/flashlight.h"
#include "devices/gpio.h"

void flashlight_init() {
    tlmm_cfg(FLASHLIGHT_GPIO, GPIO_NO_PULL, GPIO_FUNC_GPIO, GPIO_2MA,
             GPIO_OUTPUT);
    flashlight_disable();
}

void flashlight_enable() {
    tlmm_set_mode(FLASHLIGHT_GPIO, GPIO_HIGH);
}

void flashlight_disable() {
    tlmm_set_mode(FLASHLIGHT_GPIO, GPIO_LOW);
}

void flashlight_set(bool enable) {
    if (enable)
        flashlight_enable();
    else
        flashlight_disable();
}
