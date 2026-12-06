#include "led-task.h"
#include "led.h"
#include "pico/time.h"
static led_state_t state;
static uint32_t period_ms = 1000;
static uint64_t last_toggle_us;

static bool period_elapsed(uint64_t *last_us, uint64_t interval)
{
    if (time_us_64() - *last_us < interval) return false;
    *last_us += interval;
    return true;
}
void led_task_set_state(led_state_t next)
{
    state = next;
    led_set(state == LED_STATE_ON);
    last_toggle_us = time_us_64();
}
void led_task_init(void)
{
    led_init();
    led_task_set_state(LED_STATE_OFF);
}
void led_task_handle(void)
{
    switch (state) {
    case LED_STATE_BLINK:
        if (period_elapsed(&last_toggle_us, (uint64_t)period_ms * 500)) led_toggle();
        break;
    default: break;
    }
}
led_state_t led_task_get_state(void) { return state; }
uint32_t led_task_get_period_ms(void) { return period_ms; }
void led_task_set_period_ms(uint32_t ms)
{
    period_ms = ms;
    last_toggle_us = time_us_64();
}
void led_task_next_state(void)
{
    led_task_set_state((state + 1) % 3);
}
