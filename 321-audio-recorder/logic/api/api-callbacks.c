#include "block-task.h"
#include "api-commands.h"
#include "platform.h"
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
           FIRMWARE_NAME, FIRMWARE_VERSION, FIRMWARE_PROJECT, DEVICE_REPO, d.board, d.serial);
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
static void get_voltage(const command_t *command)
{
    if (platform_adc_busy()) { puts("error: adc busy"); return; }
    printf("voltage: %.3f V\n", (double)platform_voltage_read());
}

static void get_temp(const command_t *command)
{
    if (platform_adc_busy()) { puts("error: adc busy"); return; }
    printf("temp: %.1f C\n", (double)platform_temp_read());
}

void api_print_telemetry(const telemetry_record_t *r) {
    printf("tm: %llu %.3f %.1f\n", r->time_us, r->voltage_v, r->temp_c);
}
static void tm_start(const command_t *cmd) {
    if (platform_adc_busy()) { puts("error: adc busy"); return; }
    uint32_t period = 100;
    if (cmd->argc > 1 || (cmd->argc && !parse_u32(cmd->argv[0], &period)))
        puts("error: usage tm_start [<period_ms>]");
    else if (!telemetry_task_start(period)) puts("error: period_ms must be at least 10");
    else printf("telemetry: started, period %u ms\n", (unsigned)period);
}
static void tm_stop(const command_t *cmd) {
    telemetry_task_stop();
    puts("telemetry: stopped");
}
static void timer_start(const command_t *cmd) {
    uint32_t period;
    if (cmd->argc != 1 || !parse_u32(cmd->argv[0], &period))
        puts("error: usage timer_blink_start <period_ms>");
    else if (!platform_blink_start(period)) puts("error: period_ms must be 10..60000");
    else printf("timer_blink: started, period %u ms\n", (unsigned)period);
}
static void timer_stop(const command_t *cmd) {
    printf("timer_blink: stopped, %u toggles\n", (unsigned)platform_blink_stop());
}
static void cap_start(const command_t *cmd) {
    uint32_t n, period;
    if (cmd->argc != 2 || !parse_u32(cmd->argv[0], &n) || !parse_u32(cmd->argv[1], &period))
        puts("error: usage cap_start <N> <period_us>");
    else if (!n || n > PLATFORM_CAPTURE_MAX || period < 10)
        puts("error: N must be 1..2000, period_us at least 10");
    else if (telemetry_task_get_state() == TELEMETRY_STATE_RUN || !platform_capture_start(n, period))
        puts("error: adc busy");
    else printf("capture: started, %u samples, period %u us\n", (unsigned)n, (unsigned)period);
}
static void cap_dump(const command_t *cmd) {
    if (!platform_capture_done()) { puts("error: no capture"); return; }
    platform_capture_t cap;
    platform_capture_get(&cap);
    printf("capture: %u samples, period %u us, interval %u..%u us, handler %.1f %%\n",
           (unsigned)cap.count, (unsigned)cap.period_us, (unsigned)cap.min_interval_us,
           (unsigned)cap.max_interval_us, cap.handler_percent);
    for (unsigned i=0; i<cap.count; ++i) {
        if (i%16 == 0) printf("cap:");
        printf(" %u", cap.samples[i]);
        if (i%16 == 15 || i+1 == cap.count) putchar(10);
    }
}
static void print_block(const uint16_t *samples, uint32_t count, uint32_t elapsed) {
    unsigned min = samples[0], max = samples[0], sum = 0;
    for (unsigned i=0; i<count; ++i) {
        if (min > samples[i]) min = samples[i];
        if (max < samples[i]) max = samples[i];
        sum += samples[i];
    }
    printf("dma_cap: %u samples in %u us, expected %u us, min %u max %u mean %.1f\n",
           (unsigned)count,(unsigned)elapsed,(unsigned)((uint64_t)count*1000000/PLATFORM_SAMPLE_RATE_HZ),min,max,(double)sum/count);
}
static void cmd_dma_cap(const command_t *cmd) {
    uint32_t n;
    if (cmd->argc != 1 || !parse_u32(cmd->argv[0], &n)) puts("error: usage dma_cap <N>");
    else if (!n || n > PLATFORM_BLOCK_MAX) puts("error: N must be 1..8192");
    else if (telemetry_task_get_state() == TELEMETRY_STATE_RUN || !block_task_start(n,print_block)) puts("error: adc busy");
}
void api_send_frame(const stream_header_t *header, const uint8_t *data, uint32_t bytes)
{
    // байты заголовка и отсчётов как они лежат в памяти
    platform_write(header, sizeof(*header));
    platform_write(data, bytes);
}

static void stream_start(const command_t *cmd) {
    uint32_t bits = 16;
    if (cmd->argc > 1 || (cmd->argc && !parse_u32(cmd->argv[0], &bits)) || (bits != 8 && bits != 16))
        puts("error: usage stream_start [8|16]");
    else if (telemetry_task_get_state() == TELEMETRY_STATE_RUN || !stream_task_start(bits)) puts("error: adc busy");
    else {
        platform_blink_start(250);
        printf("stream: started, 44100 Hz, %u bit\n", (unsigned)bits);
    }
}
static void stream_stop(const command_t *cmd) {
    stream_task_stop();
    platform_blink_stop();
    printf("stream: stopped, %u frames, %u samples, %u overruns\n",
           (unsigned)stream_task_get_frames(), (unsigned)stream_task_get_samples(), (unsigned)stream_task_get_overruns());
}
static void cmd_hang(const command_t *command)
{
    printf("hang: superloop stopped\n");

    // суперцикл больше не идёт, прерывания приходят как прежде
    while (1)
    {
    }
}

static void wdt_enable(const command_t *cmd) {
    uint32_t timeout;
    if (cmd->argc != 1 || !parse_u32(cmd->argv[0], &timeout)) puts("error: usage wdt_enable <timeout_ms>");
    else if (!platform_watchdog_enable(timeout)) puts("error: timeout_ms must be 1..8388");
    else printf("wdt: enabled, timeout %u ms\n", (unsigned)timeout);
}
static void reset_reason(const command_t *cmd) {
    uint32_t restarts;
    bool watchdog = platform_watchdog_caused_reset(&restarts);
    printf("reset: %s, restarts %u\n", watchdog ? "watchdog" : "other", (unsigned)restarts);
}
static void generate_tone(const command_t *cmd) {
    uint32_t hz;
    if (cmd->argc != 1 || !parse_u32(cmd->argv[0], &hz)) puts("error: usage generate_tone <Hz>");
    else if (!platform_tone_set(hz)) puts("error: Hz must be 0 or 20..20000");
    else if (hz) printf("tone: %u Hz\n", (unsigned)hz);
    else puts("tone: off");
}
const api_command_t commands[] = {
    {"generate_tone","set PWM tone",generate_tone,true},
    {"hang","stop superloop",cmd_hang},
    {"reset_reason","show reset cause",reset_reason},
    {"wdt_enable","enable watchdog",wdt_enable,true},
    {"stream_start","start ADC stream",stream_start,true},
    {"stream_stop","stop ADC stream",stream_stop},
    {"dma_cap","capture ADC block",cmd_dma_cap,true},
    {"cap_start","start timer capture",cap_start,true},
    {"cap_dump","print captured samples",cap_dump},
    {"timer_blink_start", "start timer blink", timer_start, true},
    {"timer_blink_stop", "stop timer blink", timer_stop},
    {"tm_start", "start telemetry", tm_start, true},
    {"tm_stop", "stop telemetry", tm_stop},
    {"get_temp", "measure chip temperature", get_temp},
    {"get_voltage", "measure voltage on GP26", get_voltage},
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











