#pragma once

#include "arena.h"
#include "config.h"
#include "result.h"

#define COMMAND(function)                                                      \
    (Command) { .name = #function, .func = function }

typedef struct Command
{
    const char* name;
    int (*func)(Arena*, Arena*, int, const char* const*);
} Command;

RESULT_DEFINE(gsize_t) StrToGsizeResult;
StrToGsizeResult str_to_gsize(const char* str);

RESULT_DEFINE(double) StrToDoubleResult;
StrToDoubleResult str_to_double(const char* str);
