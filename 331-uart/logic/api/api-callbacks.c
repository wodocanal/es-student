#include "api-commands.h"
#include "uart-task/uart-task.h"
#include "block-task/block-task.h"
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
static void print_errors(uint32_t errors);
static void print_received(const uint8_t *data, size_t size, uint32_t errors) {
    for (size_t i=0; i<size; ++i) putchar(isprint(data[i]) ? data[i] : 46);
    print_errors(errors);
}
static void print_errors(uint32_t errors) {
    printf(" err:");
    if (!errors) printf(" none");
    if (errors & PLATFORM_UART_FE) printf(" FE");
    if (errors & PLATFORM_UART_PE) printf(" PE");
    if (errors & PLATFORM_UART_BE) printf(" BE");
    if (errors & PLATFORM_UART_OE) printf(" OE");
    putchar(10);
}
static void print_echo(const uint8_t *data, size_t size, uint32_t errors) {
    printf("rx: ");
    print_received(data, size, errors);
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
static void print_link_back(const uint8_t *data, size_t size, uint32_t errors) {
    printf("1->0: ");
    print_received(data, size, errors);
}
static void print_link_forth(const uint8_t *data, size_t size, uint32_t errors) {
    printf("0->1: ");
    print_received(data, size, errors);
    uart_task_start(PLATFORM_UART1, PLATFORM_UART0, data, size, print_link_back);
}
static void cmd_send(const command_t *cmd) {
    if (cmd->argc != 1) {
        printf("error: usage %s <text>\n", cmd->name);
        return;
    }
    const uint8_t *data = (const uint8_t *)cmd->argv[0];
    size_t size = strlen(cmd->argv[0]);
    bool link = strcmp(cmd->name, "link") == 0;
    if (size > ECHO_MAX) puts("error: text longer than 32");
    else if (!uart_task_start(PLATFORM_UART0, link ? PLATFORM_UART1 : PLATFORM_UART0,
                              data, size, link ? print_link_forth : print_echo))
        puts("error: uart is busy");
}
static void print_text(const uint8_t *data, size_t size, uint32_t errors) {
    printf("text: %u chars ", (unsigned)size);
    print_received(data, size, errors);
}
static void cmd_text(const command_t *cmd) {
    static const uint8_t line[] = "0123456789ABCDEFGHIJKLMNOPQRSTUV";
    if (!uart_task_start(PLATFORM_UART1, PLATFORM_UART0, line, sizeof(line)-1, print_text))
        puts("error: uart is busy");
}
static void cmd_baud_shift(const command_t *cmd) {
    char *end;
    if (cmd->argc != 1) { puts("error: usage baud_shift <percent>"); return; }
    long shift = strtol(cmd->argv[0], &end, 10);
    if (*end || end == cmd->argv[0]) { puts("error: usage baud_shift <percent>"); return; }
    if (shift < -50 || shift > 50) { puts("error: percent must be -50..50"); return; }
    uint32_t baud = platform_uart_baud_set(PLATFORM_UART1, 115200 * (100 + shift) / 100);
    printf("baud_shift: uart1 %u baud\n", (unsigned)baud);
}
static bool parse_parity(const char *arg, platform_parity_t *value) {
    if (!strcmp(arg, "even")) *value = PLATFORM_PARITY_EVEN;
    else if (!strcmp(arg, "odd")) *value = PLATFORM_PARITY_ODD;
    else if (!strcmp(arg, "none")) *value = PLATFORM_PARITY_NONE;
    else return false;
    return true;
}
static void cmd_parity(const command_t *cmd) {
    platform_parity_t rx, tx;
    if (cmd->argc != 2 || !parse_parity(cmd->argv[0], &rx) || !parse_parity(cmd->argv[1], &tx)) {
        puts("error: usage parity none|even|odd none|even|odd");
        return;
    }
    platform_uart_parity_set(PLATFORM_UART0, rx);
    platform_uart_parity_set(PLATFORM_UART1, tx);
    printf("parity: uart0 %s, uart1 %s\n", cmd->argv[0], cmd->argv[1]);
}
enum { BLOCK_SIZE = 64 };
static uint8_t block_data[BLOCK_SIZE];
static bool block_irq;

static void print_block(const uint8_t *data, size_t size, uint32_t errors) {
    platform_uart_rx_irq_set(false);
    bool match = size && size <= BLOCK_SIZE && memcmp(data, block_data, size) == 0;
    printf("block %s: %u/%u %s,", block_irq ? "irq" : "poll", (unsigned)size,
           BLOCK_SIZE, match ? "match" : "mismatch");
    print_errors(errors);
}
static void cmd_block(const command_t *cmd) {
    if (cmd->argc != 1 || (strcmp(cmd->argv[0], "irq") && strcmp(cmd->argv[0], "poll"))) {
        puts("error: usage block irq|poll");
        return;
    }
    for (size_t i = 0; i < BLOCK_SIZE; ++i) block_data[i] = (uint8_t)i;
    if (!uart_task_start(PLATFORM_UART1, PLATFORM_UART0, block_data, BLOCK_SIZE, print_block)) {
        puts("error: uart is busy");
        return;
    }
    block_irq = strcmp(cmd->argv[0], "irq") == 0;
    platform_uart_rx_irq_set(block_irq);
}
enum { SCOPE_TEXT_MAX = 4 };
static uint32_t scope_baud;
static uint8_t scope_rx[SCOPE_TEXT_MAX];
static size_t scope_size;
static uint32_t scope_errors;

static void scope_set_baud(uint32_t baud) {
    platform_uart_baud_set(PLATFORM_UART0, baud);
    platform_uart_baud_set(PLATFORM_UART1, baud);
}
static void save_scope_rx(const uint8_t *data, size_t size, uint32_t errors) {
    scope_size = size < sizeof(scope_rx) ? size : sizeof(scope_rx);
    memcpy(scope_rx, data, scope_size);
    scope_errors = errors;
}
static void print_scope(const uint16_t *samples, uint32_t count, uint32_t elapsed_us) {
    scope_set_baud(115200);
    printf("scope: %u samples, %u Hz, %u baud, uart1 ", (unsigned)count,
           PLATFORM_SAMPLE_RATE_HZ, (unsigned)scope_baud);
    print_received(scope_rx, scope_size, scope_errors);
    for (uint32_t i = 0; i < count; ++i)
        printf("%u%c", (unsigned)samples[i], (i + 1) % 16 ? ' ' : '\n');
    puts("scope: end");
    scope_baud = 0;
}
static void cmd_scope(const command_t *cmd) {
    char *end;
    long baud = cmd->argc == 2 ? strtol(cmd->argv[0], &end, 10) : 0;
    if (baud < 9600 || baud > 115200 || *end || strlen(cmd->argv[1]) > SCOPE_TEXT_MAX) {
        puts("error: usage scope <baud> <text>");
        return;
    }
    if (scope_baud || uart_task_busy()) { puts("error: uart is busy"); return; }
    scope_set_baud(baud);
    if (!block_task_start(PLATFORM_BLOCK_MAX, print_scope)) {
        scope_set_baud(115200);
        puts("error: adc busy");
        return;
    }
    scope_baud = baud;
    scope_size = 0;
    scope_errors = 0;
    uart_task_start(PLATFORM_UART0, PLATFORM_UART1, (const uint8_t *)cmd->argv[1],
                    strlen(cmd->argv[1]), save_scope_rx);
}
const api_command_t commands[] = {
    {"scope", "UART0 line on ADC: scope <baud> <text>", cmd_scope, true},
    {"block", "receive 64 bytes: block irq|poll", cmd_block, true},
    {"link","round trip between UARTs",cmd_send,true},
    {"baud_shift","shift UART1 baud by percent",cmd_baud_shift,true},
    {"text","send 32 characters",cmd_text},
    {"parity","set RX and TX parity",cmd_parity,true},
    {"echo","send text through UART",cmd_send,true},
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



