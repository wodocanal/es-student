#include "api.h"
#include "profiling.h"
#include "pico/stdlib.h"
#include "led.h"

int main(void) {
    stdio_init_all();
    stdio_text_protocol_init();
    profiling_init();
    led_init();
    uint64_t previous = time_us_64();
    while (true) {
        uint64_t now = time_us_64();
        if (now - previous >= 500000) {
            previous = now;
            led_toggle();
        }
        const command_t *command = stdio_text_protocol_handle();
        if (command) api_handle(command);
        profiling_iteration();
    }
}
