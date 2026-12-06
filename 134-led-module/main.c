#include "device.h"
#include "log.h"
#include "pico/stdlib.h"
#include "led.h"

const uint BUTTON_PIN = 15;
const uint DEBOUNCE_MS = 20;

bool get_button_debounce(uint pin)
{
    static bool stable = true;
    bool first = gpio_get(pin);
    sleep_ms(DEBOUNCE_MS);
    if (first == gpio_get(pin))
        stable = first;
    return stable;
}

void handle_command(int command)
{
    if (command == 'i')
    {
        device_info();
    }
    else if (command == 'v')
    {
        log_version();
    }
    else if (command == 'e')
    {
        led_set(true);
        LOG_INF("led %s\n", led_is_on() ? "on" : "off");
    }
    else if (command == 'd')
    {
        led_set(false);
        LOG_INF("led %s\n", led_is_on() ? "on" : "off");
    }
    else
    {
        LOG_ERR("unknown command: %c\n", command);
    }
}

int main()
{
    stdio_init_all();

    led_init();

    gpio_init(BUTTON_PIN);
    gpio_set_dir(BUTTON_PIN, GPIO_IN);
    gpio_pull_up(BUTTON_PIN);

    bool previous = true;

    while (1)
    {
        bool current = get_button_debounce(BUTTON_PIN);

        if (previous == true && current == false)
        {
            led_toggle();
            LOG_INF("led %s\n", led_is_on() ? "on" : "off");
        }

        previous = current;

        int command = getchar_timeout_us(0);

        if (command == PICO_ERROR_TIMEOUT)
        {
            continue;
        }

        LOG_DBG("got %c\n", command);
        handle_command(command);
    }
}
