#include <string.h>
#include "command.h"
#include "profiling.h"
#include "clock.h"
#include "memory.h"
#include "device.h"
#include "log.h"
#include "pico/stdlib.h"
#include "led.h"

#define LINE_SIZE 32
char line[LINE_SIZE];
uint line_length = 0;

static void cmd_info(void)
{
    device_info();
}

static void cmd_version(void)
{
    log_version();
}

static void cmd_ping(void)
{
    printf("pong\n");
}

void uptime(void)
{
    printf("uptime: %llu ms\n", time_us_64() / 1000);
}

const uint BLINK_HALF_PERIOD_MS = 500;

uint64_t last_toggle_us = 0;

void blink(void)
{
    uint64_t now_us = time_us_64();

    if (now_us - last_toggle_us >= BLINK_HALF_PERIOD_MS * 1000)
    {
        last_toggle_us = now_us;
        led_toggle();
    }
}

// At 125 MHz, roughly 500 cycles per software double division gives about 4 s.
const uint CALC_PI_TERMS = 1000000;

static double calc_pi(uint terms)
{
    double sum = 0.0;
    for (uint i=0; i<terms; ++i)
        sum += ((i & 1u) ? -1.0 : 1.0) / (2u*i + 1u);
    return 4.0 * sum;
}
volatile double pi_result;

void cmd_calc_pi(void)
{
    uint64_t start_us = time_us_64();
    pi_result = calc_pi(CALC_PI_TERMS);
    uint64_t spent_us = time_us_64() - start_us;

    printf("pi: %.8f\n", pi_result);
    printf("time: %llu ms\n", spent_us / 1000);
}

static void main_time_exec(void)
{
    printf("iteration avg %.2f us, max %u us\n", profiling_avg_us(), (unsigned)profiling_max_us());
}

static void main_time_reset(void)
{
    profiling_reset_max();
    puts("max reset");
}

const struct command_t commands[] = {
    { "info", cmd_info },
    { "version", cmd_version },
    { "mem_info", mem_info },
    { "fw_info", fw_info },
    { "dev_info", dev_info },
    { "boot_info", boot_info },
    { "clk_info", clk_info },
    { "uptime", uptime },
    { "calc_pi", cmd_calc_pi },
    { "main_time_exec", main_time_exec },
    { "main_time_reset", main_time_reset },
    { "clk_sys_low", clk_sys_low },
    { "clk_sys_default", clk_sys_default },
    { "ping", cmd_ping },
};

const uint command_count = sizeof(commands) / sizeof(commands[0]);

void handle_command(const char *command)
{
    for (uint i = 0; i < command_count; i++)
    {
        if (strcmp(command, commands[i].name) == 0)
        {
            if (commands[i].handler != NULL)
            {
                commands[i].handler();
            }

            return;
        }
    }

    LOG_ERR("unknown command: %s\n", command);
}

void read_line(void)
{
    int symbol = getchar_timeout_us(0);

    if (symbol == PICO_ERROR_TIMEOUT)
    {
        return;
    }

    if (symbol == '\r' || symbol == '\n')
    {
        putchar('\n');
        line[line_length] = '\0';

        if (line_length > 0)
        {
            LOG_DBG("got %s\n", line);
            handle_command(line);
        }

        line_length = 0;
        return;
    }

    if (line_length + 1 < LINE_SIZE)
    {
        line[line_length] = (char)symbol;
        line_length = line_length + 1;
        putchar(symbol);
    }
}

int main(void)
{
    stdio_init_all();

    led_init();

    profiling_init();
    while (1)
    {
        profiling_iteration();
        blink();
        read_line();
    }
}
