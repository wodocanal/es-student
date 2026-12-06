#include "systime/systime.h"
#include "button-task.h"
#include "led-task.h"
#include "pico/stdlib.h"

enum debounce_state { STABLE, SETTLING };
static enum debounce_state state;
static bool pressed;
static uint32_t presses;
static uint64_t changed_us;
static const uint button_pin = 15;

void button_task_init(void)
{
    gpio_init(button_pin);
    gpio_set_dir(button_pin, GPIO_IN);
    gpio_pull_up(button_pin);
}
void button_task_handle(void)
{
    bool sample = !gpio_get(button_pin);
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
                led_task_next_state();
            }
        }
        break;
    }
}
bool button_task_is_pressed(void) { return pressed; }
uint32_t button_task_get_press_count(void) { return presses; }
