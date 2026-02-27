#pragma once

#include "arena.h"

#define COMMAND(function)                                                      \
    (Command) { .name = #function, .func = function }

typedef struct Command
{
    const char* name;
    int (*func)(Arena*, int, const char* const*);
} Command;
