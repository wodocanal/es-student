#include "stdio-text-protocol/stdio-text-protocol.h"
#include "pico/stdlib.h"
#include <stdio.h>
#include <string.h>

static char line[STDIO_TEXT_PROTOCOL_LINE_SIZE];
static size_t used;
static bool overflow;
static command_t command;

void stdio_text_protocol_init(void)
{
    used = 0;
    overflow = false;
}

const command_t *stdio_text_protocol_handle(void)
{
    int ch = getchar_timeout_us(0);
    if (ch == '\r' || ch == '\n') {
        if (!used) return NULL;
        putchar('\n');
        line[used] = 0;
        command = (command_t){.truncated = overflow};
        stdio_text_protocol_init();
        command.name = strtok(line, " ");
        for (char *word = strtok(NULL, " "); word; word = strtok(NULL, " ")) {
            if (command.argc == STDIO_TEXT_PROTOCOL_MAX_ARGS) {
                command.truncated = true;
                break;
            }
            command.argv[command.argc++] = word;
        }
        return command.name ? &command : NULL;
    }
    if ((ch == 0x08 || ch == 0x7f) && used) {
        --used;
        overflow = false;
        fputs("\b \b", stdout);
    } else if (ch >= 32 && ch <= 126) {
        if (used == sizeof(line) - 1) overflow = true;
        else {
            line[used++] = ch;
            putchar(ch);
        }
    }
    return NULL;
}
