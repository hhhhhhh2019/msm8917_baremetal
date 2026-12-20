#ifndef FLASHLIGHT_H_
#define FLASHLIGHT_H_

#define FLASHLIGHT_GPIO 93

void flashlight_init();
void flashlight_enable();
void flashlight_disable();
void flashlight_set(bool enable);

#endif
