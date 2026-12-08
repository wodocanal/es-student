#include "api-commands.h"
#include "uart-task/uart-task.h"
#include <ctype.h>
#include "firmware.h"
#include "systime/systime.h"
#include "pi-task.h"
#include "button-task.h"
#include "led-task.h"
#include "api.h"
#include "device/device.h"
#include "profiling/profiling.h"
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void info(const command_t *command) {
    device_info_t d;
    device_get_info(&d);
    printf("name: %s\nversion: %s\nproject: %s\nrepo: %s\nboard: %s\nserial: %s\n",
           DEVICE_NAME, FIRMWARE_VERSION, FIRMWARE_PROJECT, DEVICE_REPO, d.board, d.serial);
    printf("chip: manufacturer 0x%03x, part 0x%04x, revision %u\npico-sdk: %s\n",
           (unsigned)d.manufacturer, (unsigned)d.part, (unsigned)d.revision, d.sdk);
}
static void uptime(const command_t *command) { printf("uptime: %llu ms\n", systime_us()/1000); }
static void profile(const command_t *command) {
    if (!PROFILING_ENABLED) {
        puts("profiling is disabled in this build");
        return;
    }
    profiling_result_t result;
    for (unsigned i=0; profiling_get(i, &result); ++i)
        printf("%-10s count %llu mean %.2f us max %u us\n", result.name,
               result.count, result.mean_us, (unsigned)result.max_us);
}
static void reset(const command_t *command) {
    profiling_reset();
    puts("profiling reset");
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
static void pi_start(const command_t *command)
{
    uint32_t terms = 1000000;
    if (command->argc > 1 || (command->argc && !parse_u32(command->argv[0], &terms)))
        puts("error: usage pi_start [<terms>]");
    else if (!terms) puts("error: terms must be greater than 0");
    else if (!pi_task_start(terms)) puts("error: pi is busy");
    else printf("pi: started, %u terms\n", (unsigned)terms);
}
static void pi_result(const command_t *command)
{
    double value;
    uint32_t ms;
    switch (pi_task_get_result(&value, &ms)) {
    case PI_RUNNING: puts("pi: running"); break;
    case PI_READY: printf("pi: %.9f in %u ms\n", value, (unsigned)ms); break;
    default: puts("pi: not started");
    }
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
static void print_echo(const uint8_t *data, size_t size, uint32_t errors) {
    printf("rx: ");
    for (size_t i=0; i<size; ++i) putchar(isprint(data[i]) ? data[i] : 46);
    printf(" err:");
    if (!errors) printf(" none");
    if (errors & PLATFORM_UART_FE) printf(" FE");
    if (errors & PLATFORM_UART_PE) printf(" PE");
    if (errors & PLATFORM_UART_BE) printf(" BE");
    if (errors & PLATFORM_UART_OE) printf(" OE");
    putchar(10);
}
static void cmd_loop(const command_t *cmd) {
    if (cmd->argc != 1 || (strcmp(cmd->argv[0],"internal") && strcmp(cmd->argv[0],"pins"))) {
        puts("error: usage loop internal|pins");
        return;
    }
    platform_uart_loop_set(!strcmp(cmd->argv[0],"internal"));
    printf("loop: %s\n", cmd->argv[0]);
}
#define ECHO_MAX 32
static void cmd_echo(const command_t *cmd) {
    if (cmd->argc != 1) puts("error: usage echo <text>");
    else if (strlen(cmd->argv[0]) > ECHO_MAX) puts("error: text longer than 32");
    else if (!uart_task_start(PLATFORM_UART0, PLATFORM_UART0, (const uint8_t *)cmd->argv[0], strlen(cmd->argv[0]), print_echo)) puts("error: uart is busy");
}
const api_command_t commands[] = {
    {"echo","send text through UART",cmd_echo,true},
    {"loop","select UART loop",cmd_loop,true},
    {"led_enable", "enable LED", led_command, true},
    {"led_disable", "disable LED", led_command, true},
    {"led_blink", "blink LED", led_command, true},
    {"led_period", "set period in milliseconds", led_command, true},
    {"button", "button state and press count", button_status},
    {"info", "device passport", info},
    {"uptime", "time since reset", uptime},
    {"pi_start", "start calculation", pi_start, true},
    {"pi", "calculation result", pi_result},
    {"profiling", "superloop iteration: average and maximum", profile},
    {"profiling_reset", "reset maximum iteration", reset},
};

const size_t command_count = sizeof(commands) / sizeof(commands[0]);



