#pragma once

#include <stdint.h>
#include <stdio.h>

#include "arena.h"
#include "result.h"

constexpr size_t COMMAND_MAX_ARGUMENT_COUNT = 16;

/**
 * @enum CommandArgumentType
 * @brief Represents the type of a command argument.
 */
typedef enum CommandArgumentType
{
    COMMAND_ARGUMENT_TYPE_NONE,
    COMMAND_ARGUMENT_TYPE_INTEGER,
    COMMAND_ARGUMENT_TYPE_STRING,
    COMMAND_ARGUMENT_TYPE_FLOAT,
    COMMAND_ARGUMENT_TYPE_FILE_READ,
    COMMAND_ARGUMENT_TYPE_FILE_WRITE,
} CommandArgumentType;

/**
 * @struct CommandArgumentDefinition
 * @brief Defines the type and name of a command argument.
 */
typedef struct CommandArgumentDefinition
{
    CommandArgumentType type;
    const char* name;
    const char* description;
} CommandArgumentDefinition;

/**
 * @union CommandArgument
 * @brief Holds the value of a command argument.
 */
typedef union CommandArgument
{
    intmax_t integer;
    const char* string;
    double float_;
    FILE* file;
} CommandArgument;

/**
 * @brief The signature of a command function.
 *
 * @param perm_arena The arena allocator that holds permenant data.
 * @param temp_arena The arena allocator that holds temporary data.
 * @param args The command arguments.
 * @return The status of the command execution.
 */
typedef Status (*CommandFunction)(Arena* perm_arena, Arena* temp_arena,
                                  const CommandArgument* args);

/**
 * @struct Command
 * @brief Represents a CLI command.
 */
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

#define COMMAND_ARG(T, name_, description_)                                    \
    (CommandArgumentDefinition)                                                \
    {                                                                          \
        .type = COMMAND_ARGUMENT_TYPE_##T, .name = name_,                      \
        .description = description_,                                           \
    }

/**
 * @brief The entry point of the CLI.
 *
 * @param perm_arena The arena allocator that holds permenant data.
 * @param temp_arena The arena allocator that holds temporary data.
 * @param argc The number of command line arguments.
 * @param argv The command line arguments.
 * @param commands The available commands.
 * @param command_count The number of available commands.
 * @return The exit code.
 */
int Cli_main(Arena* perm_arena, Arena* temp_arena, int argc,
             const char* const* argv, const Command* commands,
             size_t command_count);
