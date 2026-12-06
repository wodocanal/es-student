#include "button-task.h"
#include "systime/systime.h"
#include "platform.h"

enum debounce_state { STABLE, SETTLING };
static enum debounce_state state;
static bool pressed;
static uint32_t presses;
static uint64_t changed_us;
static void (*notify_press)(void);

void button_task_init(void (*on_press)(void))
{
    notify_press = on_press;
}
void button_task_handle(void)
{
    bool sample = platform_button_read();
    switch (state) {
    case STABLE:
        if (sample != pressed) {
            changed_us = systime_us();
            state = SETTLING;
        }
        break;
    case SETTLING:
        if (sample == pressed) state = STABLE;
        else if (systime_us() - changed_us >= 20000) {
            state = STABLE;
            pressed = sample;
            if (pressed) {
                ++presses;
                if (notify_press) notify_press();
            }
        }
        break;
    }
}
bool button_task_is_pressed(void) { return pressed; }
uint32_t button_task_get_press_count(void) { return presses; }
