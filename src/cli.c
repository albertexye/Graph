#include <assert.h>
#include <errno.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cli.h"
#include "result.h"

RESULT_DEFINE(size_t) StrToSizeResult;
/**
 * @brief Converts a string to a size_t.
 *
 * @param str The string to convert.
 * @return The converted size_t or an error.
 */
static StrToSizeResult Cli_strToSize(const char* const str)
{
    char* end_ptr;
    errno = 0;
    constexpr int BASE = 10;
    const auto value = strtoull(str, &end_ptr, BASE);
    if (end_ptr == str)
    {
        return (StrToSizeResult)RESULT_ERROR("invalid integer");
    }
    if (errno == ERANGE || value > SIZE_MAX)
    {
        return (StrToSizeResult)RESULT_ERROR("integer out of range");
    }
    if (*end_ptr != '\0')
    {
        return (StrToSizeResult)RESULT_ERROR("invalid integer");
    }
    return (StrToSizeResult)RESULT_OK((size_t)value);
}

RESULT_DEFINE(double) StrToDoubleResult;

/**
 * @brief Converts a string to a double.
 *
 * @param str The string to convert.
 * @return The converted double or an error.
 */
static StrToDoubleResult Cli_strToDouble(const char* const str)
{
    char* end_ptr;
    errno = 0;
    const auto value = strtod(str, &end_ptr);
    if (errno == ERANGE)
    {
        return (StrToDoubleResult)RESULT_ERROR("float out of range");
    }
    if (end_ptr == str || *end_ptr != 0)
    {
        return (StrToDoubleResult)RESULT_ERROR("invalid number");
    }
    return (StrToDoubleResult)RESULT_OK(value);
}

/**
 * @brief Prints help information for a command.
 *
 * @param command The command to print help for.
 */
static void Cli_printCommandHelp(const Command* const command)
{
    printf("%s - %s\nSyntax: %s", command->name, command->desc, command->name);
    for (size_t i = 0; i < COMMAND_MAX_ARGUMENT_COUNT &&
                       command->args[i].type != COMMAND_ARGUMENT_TYPE_NONE;
         ++i)
    {
        printf(" [%s]", command->args[i].name);
    }
    printf("\n");
    for (size_t i = 0; i < COMMAND_MAX_ARGUMENT_COUNT &&
                       command->args[i].type != COMMAND_ARGUMENT_TYPE_NONE;
         ++i)
    {
        printf("\t%s: ", command->args[i].name);
        switch (command->args[i].type)
        {
        case COMMAND_ARGUMENT_TYPE_NONE:
            unreachable();
        case COMMAND_ARGUMENT_TYPE_STRING:
            printf("string");
            break;
        case COMMAND_ARGUMENT_TYPE_SIZE:
            printf("positive integer");
            break;
        case COMMAND_ARGUMENT_TYPE_FLOAT:
            printf("float");
            break;
        case COMMAND_ARGUMENT_TYPE_FILE_READ:
            printf("read-only file path");
            break;
        case COMMAND_ARGUMENT_TYPE_FILE_WRITE:
            printf("write-only file path");
            break;
        }
        printf("\n");
    }
}

/**
 * @brief Runs a command.
 *
 * @param perm_arena The permanent arena.
 * @param temp_arena The temporary arena.
 * @param argc The number of command line arguments.
 * @param argv The command line arguments.
 * @param command The command to run.
 * @return Whether the command was successful.
 */
static bool Cli_runCommand(Arena* const perm_arena, Arena* const temp_arena,
                           const int argc, const char* const* const argv,
                           const Command* const command)
{
    assert(argc >= 2);
    CommandArgument args[COMMAND_MAX_ARGUMENT_COUNT] = {};
    size_t args_len = 0;
    for (;
         args_len < COMMAND_MAX_ARGUMENT_COUNT && args_len < (size_t)(argc - 2);
         ++args_len)
    {
        const CommandArgumentDefinition arg_def = command->args[args_len];
        switch (arg_def.type)
        {
        case COMMAND_ARGUMENT_TYPE_NONE:
            fprintf(stderr, "Too many arguments.\n");
            goto error;
        case COMMAND_ARGUMENT_TYPE_STRING:
            args[args_len] = (CommandArgument){.string = argv[args_len + 2]};
            break;
        case COMMAND_ARGUMENT_TYPE_SIZE:
        {
            const auto result = Cli_strToSize(argv[args_len + 2]);
            if (!result.success)
            {
                RESULT_PRINT(result);
                goto error;
            }
            args[args_len] = (CommandArgument){.size = result.value.data};
            break;
        }
        case COMMAND_ARGUMENT_TYPE_FLOAT:
        {
            const auto result = Cli_strToDouble(argv[args_len + 2]);
            if (!result.success)
            {
                RESULT_PRINT(result);
                goto error;
            }
            args[args_len] = (CommandArgument){.float_ = result.value.data};
            break;
        }
        case COMMAND_ARGUMENT_TYPE_FILE_READ:
        {
            FILE* const file = fopen(argv[args_len + 2], "rb");
            if (file == nullptr)
            {
                fprintf(stderr, "Failed to open file '%s'.\n",
                        argv[args_len + 2]);
                goto error;
            }
            args[args_len] = (CommandArgument){.file = file};
            break;
        }
        case COMMAND_ARGUMENT_TYPE_FILE_WRITE:
        {
            FILE* const file = fopen(argv[args_len + 2], "wb");
            if (file == nullptr)
            {
                fprintf(stderr, "Failed to open file '%s'.\n",
                        argv[args_len + 2]);
                goto error;
            }
            args[args_len] = (CommandArgument){.file = file};
            break;
        }
        }
    }
    if ((size_t)(argc - 2) < COMMAND_MAX_ARGUMENT_COUNT &&
        command->args[args_len].type != COMMAND_ARGUMENT_TYPE_NONE)
    {
        fprintf(stderr, "Too few arguments.\n");
        goto error;
    }
    const bool result = command->func(perm_arena, temp_arena, args);
    for (size_t i = 0; i < args_len; ++i)
    {
        switch (command->args[i].type)
        {
        case COMMAND_ARGUMENT_TYPE_FILE_READ:
        case COMMAND_ARGUMENT_TYPE_FILE_WRITE:
            fclose(args[i].file);
            break;
        default:
            break;
        }
    }
    return result;
error:
    Cli_printCommandHelp(command);
    return false;
}

/**
 * @brief Handles the 'help' command.
 *
 * @param argc The number of command line arguments.
 * @param argv The command line arguments.
 * @param commands The available commands.
 * @param command_count The number of available commands.
 */
static void Cli_help(const int argc, const char* const* const argv,
                     const Command* const commands, const size_t command_count)
{
    if (argc == 2)
    {
        printf("Graph Utility\n\nCommands:\n");
        for (size_t i = 0; i < command_count; ++i)
        {
            printf("\t%s - %s\n", commands[i].name, commands[i].desc);
        }
        printf("\nFor command argument help, use `help [command_name]`.\n");
        return;
    }
    const char* const command_name = argv[2];
    bool command_fount = false;
    for (size_t i = 0; i < command_count; ++i)
    {
        if (strcmp(command_name, commands[i].name))
        {
            continue;
        }
        Cli_printCommandHelp(commands + i);
        command_fount = true;
        break;
    }
    if (!command_fount)
    {
        fprintf(stderr,
                "Unknown command: `%s`.\nUse `help` to see all commands.\n",
                command_name);
    }
}

int Cli_main(Arena* const perm_arena, Arena* const temp_arena, const int argc,
             const char* const* const argv, const Command* const commands,
             const size_t command_count)
{
    if (argc < 2)
    {
        fprintf(stderr,
                "No command specified.\nUse `help` to see all commands.\n");
        return EXIT_FAILURE;
    }

    const char* const command_name = argv[1];
    if (strcmp(command_name, "help") == 0)
    {
        Cli_help(argc, argv, commands, command_count);
        return EXIT_SUCCESS;
    }

    bool command_found = false;
    bool command_success = false;
    for (size_t i = 0; i < command_count; ++i)
    {
        if (strcmp(commands[i].name, command_name))
        {
            continue;
        }
        command_success =
            Cli_runCommand(perm_arena, temp_arena, argc, argv, commands + i);
        command_found = true;
        break;
    }

    if (!command_found)
    {
        fprintf(stderr,
                "Unknown command: `%s`.\nUse `help` to see all commands.\n",
                command_name);
        command_success = false;
    }

    return command_success ? EXIT_SUCCESS : EXIT_FAILURE;
}
