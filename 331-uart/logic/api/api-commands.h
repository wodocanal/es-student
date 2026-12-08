#pragma once
#include "api.h"
#include <stddef.h>
typedef struct {
    const char *name;
    const char *help;
    void (*callback)(const command_t *);
    bool takes_args;
} api_command_t;

extern const api_command_t commands[];
extern const size_t command_count;
