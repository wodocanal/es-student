#include "platform.h"
#include "pico/stdlib.h"
static const uint button_pins[] = {15, 14};
void platform_init(void)
{
    stdio_init_all();
    gpio_init(PICO_DEFAULT_LED_PIN);
    gpio_set_dir(PICO_DEFAULT_LED_PIN, GPIO_OUT);
    for (unsigned i=0; i<2; ++i) {
        uint button_pin = button_pins[i];
        gpio_init(button_pin);
    gpio_set_dir(button_pin, GPIO_IN);
        gpio_pull_up(button_pin);
    }
}
void platform_led_set(bool on) { gpio_put(PICO_DEFAULT_LED_PIN, on); }
bool platform_button_read(unsigned index) { return index < 2 && !gpio_get(button_pins[index]); }

