#include "firmware.h"
#include "device/device.h"
#include "logging/log.h"
#include "pi-task.h"
#include "button-task.h"
#include "api.h"
#include "profiling/profiling.h"
#include "platform.h"
#include "led-task.h"

enum stopwatch_id { LOOP, COMMAND, LED, BUTTON, PI };

int main(void) {
    platform_init();
    stdio_text_protocol_init();
    LOG_INF("%s %s\n", DEVICE_NAME, FIRMWARE_VERSION);
    profiling_stopwatch_init(LOOP, "loop");
    profiling_stopwatch_init(COMMAND, "command");
    profiling_stopwatch_init(LED, "led");
    profiling_stopwatch_init(BUTTON, "button");
    profiling_stopwatch_init(PI, "pi");
    led_task_init();
    button_task_init(0, led_task_next_state, led_task_blink);
    button_task_init(1, led_task_next_period, 0);
    while (true) {
        profiling_start(LOOP);
        profiling_start(LED);
        led_task_handle();
        profiling_stop(LED);
        profiling_start(BUTTON);
        button_task_handle(0);
        button_task_handle(1);
        profiling_stop(BUTTON);
        profiling_start(PI);
        pi_task_handle();
        profiling_stop(PI);
        profiling_start(COMMAND);
        const command_t *command = stdio_text_protocol_handle();
        if (command) api_handle(command);
        profiling_stop(COMMAND);
        profiling_stop(LOOP);
    }
}




