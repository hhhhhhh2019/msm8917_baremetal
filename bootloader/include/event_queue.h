#ifndef EVENT_H_
#define EVENT_H_

typedef enum {
    EV_NONE         = 0,
    EV_BTN_VOL_UP   = 1 << 0,
    EV_BTN_VOL_DOWN = 1 << 1,
    EV_BTN_POWER    = 1 << 2,
} event_t;

void event_subscribe(u64 event_mask);
event_t event_wait();
void event_send(event_t);

#endif
