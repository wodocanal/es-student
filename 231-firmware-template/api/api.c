#include "button-task.h"
#include "led-task.h"
#include "api.h"
#include "device.h"
#include "profiling.h"
#include "pico/stdlib.h"
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    const char *name;
    const char *help;
    void (*callback)(const command_t *);
} api_command_t;

static void help(const command_t *command);
static void info(const command_t *command) { device_info(); }
static void uptime(const command_t *command) { printf("uptime: %llu ms\n", time_us_64()/1000); }
static void profile(const command_t *command) {
    printf("iteration avg %.2f us, max %u us\n", profiling_avg_us(), (unsigned)profiling_max_us());
}
static void reset(const command_t *command) {
    profiling_reset_max();
    puts("max reset");
}
static bool parse_u32(const char *text, uint32_t *value) {
    if (*text < '0' || *text > '9') return false;
    char *end;
    errno = 0;
    unsigned long result = strtoul(text, &end, 10);
    if (*end || errno == ERANGE) return false;
    *value = result;
    return true;
}
static void calc_pi(const command_t *command) {
    uint32_t terms = 1000000;
    if (command->argc > 1 || (command->argc && !parse_u32(command->argv[0], &terms)) || !terms) {
        puts("error: usage calc_pi [terms]");
        return;
    }
    uint64_t start = time_us_64();
    double sum = 0;
    for (uint32_t i=0; i<terms; ++i)
        sum += (i % 2 ? -1.0 : 1.0) / (2.0*i+1.0);
    printf("pi: %.9f\ntime: %llu ms\n", 4*sum, (time_us_64()-start)/1000);
}
static void led_command(const command_t *cmd)
{
    if (!strcmp(cmd->name, "led_period")) {
        uint32_t period;
        if (cmd->argc != 1 || !parse_u32(cmd->argv[0], &period)) {
            puts("error: usage led_period <period_ms>");
            return;
        }
        if (!period) {
            puts("error: period_ms must be greater than 0");
            return;
        }
        led_task_set_period_ms(period);
    } else {
        if (cmd->argc) {
            printf("error: usage %s\n", cmd->name);
            return;
        }
        if (!strcmp(cmd->name, "led_enable")) led_task_set_state(LED_STATE_ON);
        else if (!strcmp(cmd->name, "led_disable")) led_task_set_state(LED_STATE_OFF);
        else led_task_set_state(LED_STATE_BLINK);
    }
    const char *names[] = {"off", "on", "blink"};
    printf("led: %s, period %u ms\n", names[led_task_get_state()], (unsigned)led_task_get_period_ms());
}
static void button_status(const command_t *command)
{
    printf("button: %s, presses %u\n", button_task_is_pressed() ? "pressed" : "released",
           (unsigned)button_task_get_press_count());
}
static const api_command_t commands[] = {
    {"led_enable", "enable LED", led_command},
    {"led_disable", "disable LED", led_command},
    {"led_blink", "blink LED", led_command},
    {"led_period", "set period in milliseconds", led_command},
    {"button", "button state and press count", button_status},
    {"help", "list of commands", help},
    {"info", "device passport", info},
    {"uptime", "time since reset", uptime},
    {"calc_pi", "calculate pi: calc_pi [terms]", calc_pi},
    {"main_time_exec", "superloop iteration: average and maximum", profile},
    {"main_time_reset", "reset maximum iteration", reset},
};
static void help(const command_t *command) {
    for (size_t i=0; i<count_of(commands); ++i)
        printf("%-16s %s\n", commands[i].name, commands[i].help);
}
void api_handle(const command_t *command) {
    if (command->truncated) {
        puts("error: command longer than 63 characters or 4 arguments");
        return;
    }
    for (size_t i=0; i<count_of(commands); ++i) {
        if (strcmp(command->name, commands[i].name)) continue;
        if (command->argc && commands[i].callback != calc_pi && commands[i].callback != led_command)
            printf("error: usage %s\n", command->name);
        else commands[i].callback(command);
        return;
    }
    printf("error: unknown command '%s', try help\n", command->name);
}


