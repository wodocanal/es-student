#include "platform.h"
#include "pico/stdlib.h"
static const uint button_pin = 15;
void platform_init(void)
{
    stdio_init_all();
    gpio_init(PICO_DEFAULT_LED_PIN);
    gpio_set_dir(PICO_DEFAULT_LED_PIN, GPIO_OUT);
    gpio_init(button_pin);
    gpio_set_dir(button_pin, GPIO_IN);
    gpio_pull_up(button_pin);
}
void platform_led_set(bool on) { gpio_put(PICO_DEFAULT_LED_PIN, on); }
bool platform_button_read(void) { return !gpio_get(button_pin); }
