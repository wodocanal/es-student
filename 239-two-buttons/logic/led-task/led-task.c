#include "led-task.h"
#include "systime/systime.h"
#include "platform.h"
static bool level;
static led_state_t state;
static uint32_t period_ms = 1000;
static uint64_t last_toggle_us;


void led_task_set_state(led_state_t next)
{
    state = next;
    level = state == LED_STATE_ON;
    platform_led_set(level);
    last_toggle_us = systime_us();
}
void led_task_init(void)
{

    led_task_set_state(LED_STATE_OFF);
}
void led_task_handle(void)
{
    switch (state) {
    case LED_STATE_BLINK:
        if (systime_period_elapsed(&last_toggle_us, (uint64_t)period_ms * 500)) {
            level = !level;
            platform_led_set(level);
        }
        break;
    default: break;
    }
}
led_state_t led_task_get_state(void) { return state; }
uint32_t led_task_get_period_ms(void) { return period_ms; }
void led_task_set_period_ms(uint32_t ms)
{
    period_ms = ms;
    last_toggle_us = systime_us();
}
void led_task_next_state(void)
{
    led_task_set_state((state + 1) % 3);
}
void led_task_next_period(void)
{
    uint32_t next = period_ms == 250 ? 500 : period_ms == 500 ? 1000 : 250;
    led_task_set_period_ms(next);
}
void led_task_blink(void) { led_task_set_state(LED_STATE_BLINK); }
