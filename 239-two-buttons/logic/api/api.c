#include "api.h"
#include "api-commands.h"
#include <stdio.h>
#include <string.h>
static void help(const command_t *command) {
    puts("help             list of commands");
    for (size_t i=0; i<command_count; ++i)
        printf("%-16s %s\n", commands[i].name, commands[i].help);
}
void api_handle(const command_t *command) {
    if (command->truncated) {
        puts("error: command longer than 63 characters or 4 arguments");
        return;
    }
    if (!strcmp(command->name, "help")) {
        if (command->argc) puts("error: usage help");
        else help(command);
        return;
    }
    for (size_t i=0; i<command_count; ++i) {
        if (strcmp(command->name, commands[i].name)) continue;
        if (command->argc && !commands[i].takes_args)
            printf("error: usage %s\n", command->name);
        else commands[i].callback(command);
        return;
    }
    printf("error: unknown command '%s', try help\n", command->name);
}
