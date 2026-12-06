#include "button-task.h"
#include "systime/systime.h"
#include "platform.h"
enum debounce_state { STABLE, SETTLING };
typedef struct {
    enum debounce_state state;
    bool pressed;
    uint32_t presses;
    uint64_t changed_us;
    button_callback_t on_press;
} button_t;
static button_t buttons[2];

void button_task_init(unsigned id, button_callback_t on_press)
{
    buttons[id] = (button_t){.on_press = on_press};
}
void button_task_handle(unsigned id)
{
    button_t *b = &buttons[id];
    bool sample = platform_button_read(id);
    uint64_t now = systime_us();
    switch (b->state) {
    case STABLE:
        if (sample != b->pressed) {
            b->changed_us = now;
            b->state = SETTLING;
        }
        break;
    case SETTLING:
        if (sample == b->pressed) b->state = STABLE;
        else if (now - b->changed_us >= 20000) {
            b->state = STABLE;
            b->pressed = sample;
            if (sample) {
                ++b->presses;
                b->on_press();
            }
        }
        break;
    }
}
bool button_task_is_pressed(unsigned id) { return buttons[id].pressed; }
uint32_t button_task_get_press_count(unsigned id) { return buttons[id].presses; }
