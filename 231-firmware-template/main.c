#include "pi-task.h"
#include "button-task.h"
#include "api.h"
#include "profiling.h"
#include "pico/stdlib.h"
#include "led-task.h"

int main(void) {
    stdio_init_all();
    stdio_text_protocol_init();
    profiling_init();
    led_task_init();
    button_task_init();
    while (true) {
        led_task_handle();
        button_task_handle();
        pi_task_handle();
        const command_t *command = stdio_text_protocol_handle();
        if (command) api_handle(command);
        profiling_iteration();
    }
}



