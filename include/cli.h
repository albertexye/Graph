#pragma once

#include <stdio.h>

#include "arena.h"

constexpr size_t COMMAND_MAX_ARGUMENT_COUNT = 16;

typedef enum CommandArgumentType
{
    COMMAND_ARGUMENT_TYPE_NONE,
    COMMAND_ARGUMENT_TYPE_SIZE,
    COMMAND_ARGUMENT_TYPE_STRING,
    COMMAND_ARGUMENT_TYPE_FLOAT,
    COMMAND_ARGUMENT_TYPE_FILE_READ,
    COMMAND_ARGUMENT_TYPE_FILE_WRITE,
} CommandArgumentType;

typedef struct CommandArgumentDefinition
{
    CommandArgumentType type;
    const char* name;
} CommandArgumentDefinition;

typedef union CommandArgument
{
    size_t size;
    const char* string;
    double float_;
    FILE* file;
} CommandArgument;

typedef bool (*CommandFunction)(Arena* perm_arena, Arena* temp_arena,
                                const CommandArgument* args);

typedef struct Command
{
    const char* name;
    const char* desc;
    CommandFunction func;
    CommandArgumentDefinition args[COMMAND_MAX_ARGUMENT_COUNT];
} Command;

#define COMMAND(function, description, ...)                                    \
    (Command)                                                                  \
    {                                                                          \
        .name = #function, .desc = description, .func = function,              \
        .args = {__VA_ARGS__},                                                 \
    }

#define COMMAND_ARG(T, name_)                                                  \
    (CommandArgumentDefinition)                                                \
    {                                                                          \
        .type = COMMAND_ARGUMENT_TYPE_##T, .name = name_                       \
    }

int Cli_main(Arena* perm_arena, Arena* temp_arena, int argc,
             const char* const* argv, const Command* commands,
             size_t command_count);
